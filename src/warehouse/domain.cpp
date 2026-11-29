#include "warehouse/domain.hpp"

#include <stdexcept>

namespace {
    //判断ID是否非法
    bool invalid_id(const std::string& id){
        return id.empty() || id.front() == ' ' || id.back() == ' ' || id.front() == '\t' || id.back() == '\t'
        || id.front() == '\n' || id.back() == '\n' || id.front() == '\r' || id.back() == '\r';    }
}
namespace warehouse {

void Inventory::add_station(const std::string& station_id, int stock) {
    //添加站点
    if (invalid_id(station_id) || stock < 0 || stations_.count (station_id) > 0){
        throw std::invalid_argument("invalid id");
    }
    //检查后写入
    PickStation s;
    s.id = station_id;
    s.stock = stock;
    s.robot_state = RobotState::idle;
    s.current_order_id = "";
    stations_[station_id] = s;
}

std::optional<PickStation> Inventory::station(
    const std::string& station_id) const {
        //按ID查询
        auto it = stations_.find(station_id);
        if (it == stations_.end()) {
            return std::nullopt;
        }
        return it -> second;
}

std::vector<PickStation> Inventory::stations() const {
    //列出所有站点
    std::vector<PickStation> result;
    for (auto pair:stations_){
        result.push_back(pair.second);
    }
    return result;
}

std::vector<PickStation> Inventory::available_for(const Order& order) const {
    //筛选合格候选站
    std::vector<PickStation> result;
    for (auto pair:stations_){
        PickStation s = pair.second;
        if (s.robot_state == RobotState::idle && s.stock >= order.quantity){
            result.push_back(s);
        }
    }
    return result;
}

bool Inventory::reserve(const Order& order, const std::string& station_id) {
    //原子派单：先做全部合法性校验，再改状态
    if (invalid_id(order.id) || order.quantity <= 0) {
        return false;
    }
    auto it = stations_.find(station_id);
    if (it == stations_.end()){
        return false;
    }
    PickStation& s = it -> second;
    if (s.robot_state == RobotState::busy || s.stock < order.quantity){
        return false;
    }
    s.stock = s.stock - order.quantity;
    s.robot_state = RobotState::busy;
    s.current_order_id = order.id;
    return true;
}

bool Inventory::finish(const std::string& station_id,
                       const std::string& order_id) {
    //完成订单
    auto it = stations_.find(station_id);
    if (it == stations_.end()){
        return false;
    }
    PickStation& s = it -> second;
    if(s.robot_state == RobotState::idle || s.current_order_id != order_id){
        return false;
    }
    s.robot_state = RobotState::idle;
    s.current_order_id = "";
    return true;
}

}  // namespace warehouse
