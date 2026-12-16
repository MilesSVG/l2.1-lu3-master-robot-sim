#include <rclcpp/rclcpp.hpp>
#include <warehouse_interfaces/msg/lock_state.hpp>
#include <warehouse_interfaces/srv/request_transfer.hpp>


#include <string>
#include <memory>
#include <functional>
#include <cstdint>

using RequestTransfer = warehouse_interfaces::srv::RequestTransfer;
using LockState = warehouse_interfaces::msg::LockState;

class MasterNode : public rclcpp::Node
{
public:
    MasterNode() : Node("master_node")
    {

        lock_state_ = LockState::FREE;
        
        // Publisher voor sluisstatus
        lock_publisher_ = this->create_publisher<LockState>(
            "/lock_state",
            rclcpp::QoS(10).reliable().transient_local()
        );

        // Service voor overdrachtsaanvragen
        request_transfer_service_ =
            this->create_service<RequestTransfer>(
                "/request_transfer",
                std::bind(
                    &MasterNode::handleTransferRequest,
                    this,
                    std::placeholders::_1,
                    std::placeholders::_2
                )
            );

        // Publiceer de beginstatus
        publishLockState();

        RCLCPP_INFO(
            this->get_logger(),
            "Master node started. Lock is FREE."
        );
        
    }

private:

    uint8_t lock_state_;

    std::string reserved_by_;
    std::string current_transfer_id_;
    std::string destination_zone_;

    int transfer_counter_ = 0;

    rclcpp::Publisher<LockState>::SharedPtr lock_publisher_;

    rclcpp::Service<RequestTransfer>::SharedPtr request_transfer_service_;

    void handleTransferRequest(
        const std::shared_ptr<RequestTransfer::Request> request,
        std::shared_ptr<RequestTransfer::Response> response)
    {
        RCLCPP_INFO(
            this->get_logger(),
            "Transfer requested by %s for zone %s",
            request->robot_id.c_str(),
            request->destination_zone.c_str()
        );

        // Controleer of de sluis vrij is
        if (lock_state_ != LockState::FREE)
        {
            response->accepted = false;
            response->transfer_id = "";
            response->message = "Lock is currently occupied";

            RCLCPP_WARN(
                this->get_logger(),
                "Transfer rejected: lock is occupied"
            );

            return;
        }

        // Controleer of de aanvraag geldig is
        const std::string &robot_id = request->robot_id;
        const std::string &destination = request->destination_zone;

        bool valid_request =
            (robot_id == "A1" || robot_id == "A2" ||
             robot_id == "B1" || robot_id == "B2");

        if (!valid_request)
        {
            response->accepted = false;
            response->transfer_id = "";
            response->message = "Unknown robot ID";
            return;
        }

        // Controleer of de bestemming klopt
        bool valid_destination =
            ((robot_id == "A1" || robot_id == "A2") &&
             destination == "B") ||
            ((robot_id == "B1" || robot_id == "B2") &&
             destination == "A");

        if (!valid_destination)
        {
            response->accepted = false;
            response->transfer_id = "";
            response->message = "Invalid destination zone";
            return;
        }

        // Genereer een transfer ID
        transfer_counter_++;

        current_transfer_id_ =
            "TR" + std::to_string(transfer_counter_);

        // Reserveer de sluis
        lock_state_ = LockState::RESERVED_FOR_DROP;

        reserved_by_ = robot_id;
        destination_zone_ = destination;

        // Publiceer de nieuwe sluisstatus
        publishLockState();

        // Bevestig de aanvraag
        response->accepted = true;
        response->transfer_id = current_transfer_id_;
        response->message = "Transfer accepted, lock reserved";

        RCLCPP_INFO(
            this->get_logger(),
            "Transfer %s accepted. Lock reserved by %s",
            current_transfer_id_.c_str(),
            reserved_by_.c_str()
        );
    }
    
    void publishLockState()
    {
        LockState msg;

        msg.state = lock_state_;
        msg.reserved_by = reserved_by_;
        msg.transfer_id = current_transfer_id_;
        msg.destination_zone = destination_zone_;

        lock_publisher_->publish(msg);

        RCLCPP_INFO(
            this->get_logger(),
            "Lock state published: %u, reserved by: %s",
            static_cast<unsigned>(lock_state_),
            reserved_by_.c_str()
        );
    }
};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);

    auto node = std::make_shared<MasterNode>();

    rclcpp::spin(node);

    rclcpp::shutdown();

    return 0;
}