#include "dispatch/scheduler.hpp"

#include "app/cli.hpp"

#include <stdexcept>

namespace dispatch {

Scheduler::Scheduler(warehouse::Inventory& inventory,
                     std::unique_ptr<DispatchPolicy> policy,
                     audit::Trace& trace)
    : inventory_(inventory), policy_(std::move(policy)), trace_(trace) {
    if (!policy_) {
        throw std::invalid_argument("dispatch policy cannot be null");
    }
}

DispatchDecision Scheduler::submit(const warehouse::Order& order) {
    DispatchDecision ans;
    ans.accepted = false;
    ans.order_id = order.id;
    ans.station_id = "";
    ans.reason = "";
    if (!app::valid_order_id(order.id) || order.quantity <= 0) {
        ans.reason = "invalid order id or quantity";
        return ans;
    }
    std::vector<warehouse::PickStation> candidates = inventory_.available_for(order);
    auto picked = policy_ -> select(order,candidates);
    if (!picked) {
        ans.reason = "no available station";
        return ans;
    }
    //开始派单
    std::string station = *picked;
    if (!inventory_.reserve(order,station)){
        ans.reason = "reserve failed";
        return ans;
    }
    //成功 改结果+记账
    ans.accepted = true;
    ans.station_id = station;
    trace_.append("DISPATCH " + order.id + " " + station);
    return ans;
}

std::vector<DispatchDecision> Scheduler::submit_all(
    const std::vector<warehouse::Order>& orders) {
    std::vector<DispatchDecision> result;
    for (const warehouse::Order& o : orders){
        result.push_back(submit(o));
    }
    return result;
}

bool Scheduler::complete(const std::string& station_id,
                         const std::string& order_id,
                         std::string& failure_reason) {
    //完成订单
    if (!inventory_.finish(station_id,order_id)){
        failure_reason = "station not busy or order not matched";
        return false;
    }
    trace_.append("COMPLETE " + order_id + " " + station_id);
    return true;
}

//以下两个是自己加的 因为scheduler.hpp 里还声明了两个访问器 但模板 .cpp 里没给实现
const warehouse::Inventory& Scheduler::inventory() const {
    return inventory_;
}

const audit::Trace& Scheduler::trace() const {
    return trace_;
}

}  // namespace dispatch
