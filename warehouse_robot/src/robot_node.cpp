#include <rclcpp/rclcpp.hpp>
#include <warehouse_interfaces/msg/robot_status.hpp>
#include <warehouse_interfaces/msg/log_event.hpp>

#include <warehouse_interfaces/srv/execute_task.hpp>

#include <chrono>
#include <string>
#include <cstdint>
#include <functional>
#include <memory>

using namespace std::chrono_literals;

using RobotStatus = warehouse_interfaces::msg::RobotStatus;
using ExecuteTask = warehouse_interfaces::srv::ExecuteTask;
using LogEvent = warehouse_interfaces::msg::LogEvent;

class RobotNode : public rclcpp::Node
{
public:
    RobotNode() : Node("robot_node")
    {
        robot_id_ = declare_parameter<std::string>("robot_id", "A1");
        zone_ = declare_parameter<std::string>("zone", "A");

        state_ = RobotStatus::IDLE;

        // Statuspublisher
        status_publisher_ = create_publisher<RobotStatus>(
            "/robots/status", 10
        );

        // Loggingpublisher
        log_publisher_ = create_publisher<LogEvent>(
            "/system/events", 10
        );

        // Iedere robot heeft een eigen service.
        execute_task_service_ = create_service<ExecuteTask>(
            "/" + robot_id_ + "/execute_task",
            std::bind(
                &RobotNode::handleExecuteTask,
                this,
                std::placeholders::_1,
                std::placeholders::_2
            )
        );

        // Iedere seconde status publiceren.
        status_timer_ = create_wall_timer(
            1s,
            std::bind(&RobotNode::publishStatus, this)
        );

        publishStatus();
        publishLog("ROBOT_STARTED", "Robot node started");

        RCLCPP_INFO(
            get_logger(),
            "Robot %s started in zone %s",
            robot_id_.c_str(),
            zone_.c_str()
        );

    }


private:
    // Robotgegevens
    std::string robot_id_;
    std::string zone_;

    uint8_t state_;

    // Huidige opdracht
    std::string task_id_;
    std::string transfer_id_;
    std::string task_type_;
    std::string object_id_;

    // Simulatie
    int simulation_step_ = 0;

    // ROS2 publishers
    rclcpp::Publisher<RobotStatus>::SharedPtr status_publisher_;
    rclcpp::Publisher<LogEvent>::SharedPtr log_publisher_;

    // Service
    rclcpp::Service<ExecuteTask>::SharedPtr execute_task_service_;

    // Timers
    rclcpp::TimerBase::SharedPtr status_timer_;
    rclcpp::TimerBase::SharedPtr simulation_timer_;

    
    // =====================================
    // ExecuteTask callback
    // =====================================

    void handleExecuteTask(
        const std::shared_ptr<ExecuteTask::Request> request,
        std::shared_ptr<ExecuteTask::Response> response)
    {
        RCLCPP_INFO(
            get_logger(),
            "Received task %s (%s)",
            request->task_id.c_str(),
            request->task_type.c_str()
        );

        // Controleer of deze taak al actief is.
        if (!task_id_.empty() && request->task_id == task_id_)
        {
            response->accepted = true;
            response->message = "Task already accepted";
            return;
        }

        // Controleer beschikbaarheid.
        if (state_ != RobotStatus::IDLE)
        {
            response->accepted = false;
            response->message = "Robot is busy";
            return;
        }

        // Controleer taaktype.
        if (request->task_type != "DROP" &&
            request->task_type != "PICKUP")
        {
            response->accepted = false;
            response->message = "Unknown task type";
            return;
        }

        // Sla opdrachtgegevens op.
        transfer_id_ = request->transfer_id;
        task_id_ = request->task_id;
        task_type_ = request->task_type;
        object_id_ = request->object_id;

        // Robot wordt bezig.
        state_ = RobotStatus::EXECUTING_TASK;

        response->accepted = true;
        response->message = "Task accepted";

        publishStatus();

        publishLog(
            "TASK_STARTED",
            "Started " + task_type_ + " task"
        );

        startSimulation();
    }

    // =====================================
    // Simulatie starten
    // =====================================

    void startSimulation()
    {
        simulation_step_ = 0;

        simulation_timer_ = create_wall_timer(
            1s,
            std::bind(&RobotNode::simulationStep, this)
        );
    }

    // =====================================
    // Simulatiestappen
    // =====================================

    void simulationStep()
    {
        simulation_step_++;

        switch (simulation_step_)
        {
            case 1:
                publishLog(
                    "MOVING_TO_LOCK",
                    "Robot moving towards lock"
                );
                break;

            case 2:
                publishLog(
                    "LOCK_ENTERED",
                    "Robot entered lock"
                );
                break;

            case 3:
                if (task_type_ == "DROP")
                {
                    publishLog(
                        "OBJECT_DROPPED",
                        "Object " + object_id_ + " placed"
                    );
                }
                else
                {
                    publishLog(
                        "OBJECT_PICKED_UP",
                        "Object " + object_id_ + " collected"
                    );
                }
                break;

            case 4:
                publishLog(
                    "LOCK_EXITED",
                    "Robot exited lock"
                );
                break;

            case 5:
                publishLog(
                    "SAFE_POSITION_REACHED",
                    "Robot reached safe position"
                );

                finishSimulation();
                break;
        }
    }

    // =====================================
    // Simulatie afronden
    // =====================================

    void finishSimulation()
    {
        simulation_timer_->cancel();

        publishLog(
            "TASK_COMPLETED",
            task_type_ + " completed successfully"
        );

        RCLCPP_INFO(
            get_logger(),
            "Robot %s finished task %s",
            robot_id_.c_str(),
            task_id_.c_str()
        );

        // De simulatie is klaar, maar de master heeft
        // de voltooiing nog niet bevestigd.
        //
        // Daarom blijft de robot voorlopig BUSY.
        // In de volgende stap voegen we
        // ReportCompleted.srv toe.
    }

    // =====================================
    // Status publiceren
    // =====================================

    void publishStatus()
    {
        RobotStatus msg;

        msg.robot_id = robot_id_;
        msg.zone = zone_;
        msg.state = state_;

        msg.task_id = task_id_;
        msg.transfer_id = transfer_id_;

        if (state_ == RobotStatus::IDLE)
        {
            msg.message = "Robot available";
        }
        else
        {
            msg.message = "Executing or awaiting confirmation for task";
        }

        status_publisher_->publish(msg);
    }

    // =====================================
    // Logevent publiceren
    // =====================================

    void publishLog(
        const std::string &event_type,
        const std::string &message)
    {
        LogEvent event;

        event.timestamp = now();

        event.robot_id = robot_id_;
        event.transfer_id = transfer_id_;
        event.task_id = task_id_;

        event.event_type = event_type;
        event.message = message;

        log_publisher_->publish(event);

        RCLCPP_INFO(
            get_logger(),
            "[%s] %s",
            event_type.c_str(),
            message.c_str()
        );
    }
};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);

    auto node = std::make_shared<RobotNode>();
    rclcpp::spin(node);

    rclcpp::shutdown();
    return 0;
}
