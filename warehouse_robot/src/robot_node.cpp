#include <rclcpp/rclcpp.hpp>
#include <warehouse_interfaces/msg/robot_status.hpp>
#include <warehouse_interfaces/msg/log_event.hpp>

#include <chrono>
#include <string>

using namespace std::chrono_literals;

using RobotStatus = warehouse_interfaces::msg::RobotStatus;

class RobotNode : public rclcpp::Node
{
public:
    RobotNode() : Node("robot_node")
    {
        // Parameters
        robot_id_ = this->declare_parameter<std::string>(
            "robot_id", "A1"
        );

        zone_ = this->declare_parameter<std::string>(
            "zone", "A"
        );

        // Publisher
        status_publisher_ =
          this->create_publisher<RobotStatus>(
              "/robots/status",
              10
        );
        
        // Logger
        log_publisher_ =
          this->create_publisher<warehouse_interfaces::msg::LogEvent>(
              "/system/events",
              10
        );
        
        // Beginstatus
        state_ = RobotStatus::IDLE;

        // Iedere seconde status publiceren
        timer_ = this->create_wall_timer(
            1s,
            std::bind(&RobotNode::publishStatus, this)
        );
    }


private:
    std::string robot_id_;
    std::string zone_;

    std::string task_id_;
    std::string transfer_id_;

    uint8_t state_;

    rclcpp::Publisher<RobotStatus>::SharedPtr status_publisher_;
    rclcpp::TimerBase::SharedPtr timer_;

    rclcpp::Publisher<warehouse_interfaces::msg::LogEvent>::SharedPtr log_publisher_;

    void publishStatus()
    {
        RobotStatus msg;

        msg.robot_id = robot_id_;
        msg.zone = zone_;
        msg.state = state_;

        msg.task_id = task_id_;
        msg.transfer_id = transfer_id_;

        msg.message = "Robot status update";

        status_publisher_->publish(msg);

        RCLCPP_INFO(
            this->get_logger(),
            "Robot %s published status %u",
            robot_id_.c_str(),
            static_cast<unsigned>(state_)
        );
    }
    void publishLog(
        const std::string &event_type,
        const std::string &message)
    {
        warehouse_interfaces::msg::LogEvent event;

        event.timestamp = this->now();

        event.robot_id = robot_id_;
        event.transfer_id = transfer_id_;
        event.task_id = task_id_;

        event.event_type = event_type;
        event.message = message;

        log_publisher_->publish(event);
    }
};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);

    rclcpp::spin(std::make_shared<RobotNode>());

    rclcpp::shutdown();
    return 0;
}