#include "audit/trace.hpp"

#include <stdexcept>

namespace audit {

void Trace::append(const std::string& text) {
    //按插入顺序保存成功事件
    TraceEvent e;
    e.text = text;
    events_.push_back(e);
}

std::vector<TraceEvent> Trace::events() const {
    return events_;
}

void Trace::clear() {
    events_.clear();
}

}  // namespace audit
