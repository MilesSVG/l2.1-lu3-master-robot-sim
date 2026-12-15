#include <rclcpp/rclcpp.hpp>
#include <warehouse_interfaces/msg/lock_state.hpp>

using LockState = warehouse_interfaces::msg::LockState;

class MasterNode : public rclcpp::Node
{
public:
    MasterNode() : Node("master_node")
    {
        // Publisher voor sluisstatus
        lock_publisher_ = this->create_publisher<LockState>(
            "/lock_state",
            rclcpp::QoS(10).reliable().transient_local()
        );

        // Beginstatus
        publishLockState(
            LockState::FREE,
            "",
            "",
            ""
        );
    }

private:
    rclcpp::Publisher<LockState>::SharedPtr lock_publisher_;

    void publishLockState(
        uint8_t state,
        const std::string &reserved_by,
        const std::string &transfer_id,
        const std::string &destination_zone)
    {
        LockState msg;

        msg.state = state;
        msg.reserved_by = reserved_by;
        msg.transfer_id = transfer_id;
        msg.destination_zone = destination_zone;

        lock_publisher_->publish(msg);

        RCLCPP_INFO(
            this->get_logger(),
            "Lock state changed to %u",
            static_cast<unsigned>(state)
        );
    }
};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);

    rclcpp::spin(std::make_shared<MasterNode>());

    rclcpp::shutdown();
    return 0;
}