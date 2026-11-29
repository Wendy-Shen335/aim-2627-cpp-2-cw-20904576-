#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/string.hpp>

#include <chrono>
#include <string>
#include <thread>

namespace warehouse_dispatch {

// 按固定顺序发布6条事件，发完后自动退出
class SimulatorNode final : public rclcpp::Node {
public:
    SimulatorNode() : Node("warehouse_simulator") {
        // 向 /warehouse_events 话题发字符串事件
        event_publisher_ = create_publisher<std_msgs::msg::String>(
            "warehouse_events", 10);
        // 让 dispatcher 先启动并订阅好，避免第一条事件丢失
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        timer_ = create_wall_timer(
            std::chrono::milliseconds(300),
            [this]() { publish_next_event(); });
    }

private:
    void publish_next_event() {
        static const std::string events[] = {
            "ORDER O1 SKU-A 1",
            "ORDER O2 SKU-A 1",
            "ORDER O3 SKU-A 2",
            "COMPLETE O1",
            "ORDER O4 SKU-A 3",
            "WAIT 1",
        };
        // 6条都发完后，第7次定时器回调触发时才退出，保证最后一条 WAIT 有足够时间被 dispatcher 处理
        if (next_event_ == 6) {
            rclcpp::shutdown();
            return;
        }
        std_msgs::msg::String message;
        message.data = events[next_event_++];
        event_publisher_->publish(message);
    }
    unsigned int next_event_ = 0;
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr event_publisher_;
    rclcpp::TimerBase::SharedPtr timer_;
};

}  // namespace warehouse_dispatch

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<warehouse_dispatch::SimulatorNode>());
    rclcpp::shutdown();
}
