#include "audit/trace.hpp"
#include "dispatch/policy.hpp"
#include "dispatch/scheduler.hpp"
#include "warehouse/domain.hpp"

#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/string.hpp>

#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace warehouse_dispatch {
namespace {

// 固定初始状态
warehouse::Inventory make_inventory() {
    warehouse::Inventory inventory;
    inventory.add_station("S1", 3);
    inventory.add_station("S2", 2);
    return inventory;
}

}  // namespace

// 调度节点：订阅事件，调用 Q1 核心库做决策，发布结果
class DispatcherNode final : public rclcpp::Node {
public:
    explicit DispatcherNode(
        std::unique_ptr<dispatch::DispatchPolicy> dispatch_policy)
        : Node("warehouse_dispatcher"),
          inventory_(make_inventory()),
          scheduler_(inventory_, std::move(dispatch_policy), trace_) {
        // 向 /dispatch_results 发结果
        result_publisher_ = create_publisher<std_msgs::msg::String>(
            "dispatch_results", 10);
        // 收 /warehouse_events，回调里处理事件
        subscription_ = create_subscription<std_msgs::msg::String>(
            "warehouse_events", 10,
            [this](const std_msgs::msg::String::SharedPtr message) {
                handle_event(message->data);
            });
    }

private:
    void handle_event(const std::string& text) {
        // 把事件按空格拆成字段
        std::istringstream input(text);
        std::vector<std::string> fields;
        std::string field;
        while (input >> field) {
            fields.push_back(field);
        }
        // 必须查到 O1 当时分到的真实站点
        if (fields.size() == 2 && fields[0] == "COMPLETE") {
            std::string failure;
            const auto station = accepted_stations_.find(fields[1]);
            if (station == accepted_stations_.end()) {
                publish("BAD_COMPLETE", fields[1] + " unknown order");
                return;
            }
            const bool accepted = scheduler_.complete(
                station->second, fields[1], failure);
            publish(accepted ? "COMPLETE" : "BAD_COMPLETE",
                    fields[1] + (accepted ? "" : " " + failure));
            return;
        }
        // 不改状态，打印 WAITED 1 后自动退出
        if (fields.size() == 2 && fields[0] == "WAIT") {
            publish("WAITED", fields[1]);
            rclcpp::shutdown();
            return;
        }
        // 非法
        if (fields.size() != 4) {
            publish("BAD", text);
            return;
        }
        // 构造订单，交给核心库派单
        if (fields[0] == "ORDER") {
            int quantity = 0;
            try {
                quantity = std::stoi(fields[3]);
            } catch (const std::exception&) {
                publish("BAD", text);
                return;
            }
            const warehouse::Order order{fields[1], fields[2], quantity};
            const auto decision = scheduler_.submit(order);
            // 记录成功派单的订单→站点
            if (decision.accepted) {
                accepted_stations_.emplace(decision.order_id,
                                           decision.station_id);
            }
            publish(decision.accepted ? "ACCEPT" : "REJECT",
                    decision.accepted
                        ? decision.order_id + " " + decision.station_id
                        : decision.order_id);
        } else if (fields.size() == 4 && fields[0] == "COMPLETE") {
            std::string failure;
            const bool accepted = scheduler_.complete(
                fields[1], fields[2], failure);
            publish(accepted ? "COMPLETE" : "BAD_COMPLETE",
                    fields[2] + (accepted ? "" : " " + failure));
        } else {
            publish("BAD", text);
        }
    }
    // 打印到终端，同时发布到 /dispatch_results
    void publish(const std::string& status, const std::string& detail) {
        std_msgs::msg::String message;
        message.data = status + " " + detail;
        RCLCPP_INFO(get_logger(), "%s", message.data.c_str());
        result_publisher_->publish(message);
    }
    warehouse::Inventory inventory_;
    audit::Trace trace_;
    dispatch::Scheduler scheduler_;
    std::unordered_map<std::string, std::string> accepted_stations_;
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr result_publisher_;
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr subscription_;
};

}  // namespace warehouse_dispatch

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_unique<warehouse_dispatch::DispatcherNode>(
        dispatch::make_policy("priority")));
    rclcpp::shutdown();
}
