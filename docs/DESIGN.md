# Design and debugging record

## 命名空间与类职责

单向依赖：`app` → `dispatch` → `warehouse` 与 `audit`。

| 命名空间 | 核心类 / 函数 | 职责 |
| --- | --- | --- |
| `warehouse` | `Inventory`、`Order`、`PickStation`、`RobotState` | 包含库存与站点状态；`add_station`、`available_for`、`reserve`、`finish` 等函数。不依赖调度层或 ROS。 |
| `dispatch` | `DispatchPolicy` 两子类、`Scheduler`、`DispatchDecision` | 从候选站根据policy选站点；`submit` 校验 → 取候选 → 选站 → 原子扣减并写审计，`complete` 精确匹配站点与订单并完成订单。 |
| `audit` | `Trace`、`TraceEvent` | 按序记录事件，运用`append`、`events`、`clear`。不校验订单、不调用调度器。 |
| `app` | 三个校验函数、`run`、`print_trace` | 输入规范化与命令行入口 |

`Scheduler::submit` 复用 `app::valid_order_id` 属同向调用，不构成环。`python3 tools/validate_structure.py` 输出 `Structure OK`。

## 策略差异对比

均继承 `DispatchPolicy`，由 `make_policy("priority")` / `make_policy("stock")` 切换。

| 策略 | 决策规则 |
| --- | --- |
| `priority` | 选列表首项 |
| `stock` | 选库存最多者；并列时取字典序较小者 |

示例：S1 库存 3、S2 库存 5，均 idle，订单 `O1 / SKU-A / 1` → priority 选 S1，stock 选 S2。

## 状态转换表

| 操作 | 条件 | 库存 | 机器人 | 当前订单 | 审计轨迹 |
| --- | --- | --- | --- | --- | --- |
| 派单成功 | 订单合法、有合格候选站 | 减去数量 | idle → busy | 写入订单 ID | 追加 `DISPATCH O S` |
| 完成成功 | 站点 busy 且订单号一致 | 不恢复 | busy → idle | 清空 | 追加 `COMPLETE O S` |
| 派单失败 | 数量 ≤ 0、ID 非法、无候选站 | 无副作用 | 无副作用 | 无副作用 | 不追加 |
| 重复 / 错误完成 | 站点不忙或订单号不匹配 | 无副作用 | 无副作用 | 无副作用 | 不追加 |

边界：注册时库存不得为负、ID 不得含首尾空白，重复注册抛 `std::invalid_argument`；整单不拆分；库存不得为负。

## Q4 调试证据

复现输入：S1=3、S2=5，均 idle；提交 O1(2)、O2(6)、完成 O1、提交 O3(1)。

错误输出 `S1 no -1 yes 0`，修复后 `S1 no 5 yes 0`。根因：旧代码先 `item.second -= quantity`，再判断库存是否不足，导致拒绝 O2 时把 S2 扣成 -1。修复为"先校验、后修改"：入口拦截数量 ≤ 0；库存不足立即拒绝且不扫描后续站；全部通过后才扣减、置 busy、写订单号。

```cpp
// 修复前
item.second -= quantity;
if (item.second < quantity) return {false, "", "insufficient stock"};

// 修复后
if (item.second < quantity) return {false, "", "insufficient stock"};
item.second -= quantity;
```

## 修复前输出记录

初始版本输出 `S1 no -1 yes 0`，题面 4.2.1 已给出；Q4 为独立程序，修复前的原始版本未单独提交，故按题面允许的方式手工记录初始输出、修复后输出 `S1 no 5 yes 0` 及上述缺陷分析，不依赖 Git 还原。

## 边界验证记录

实例化 `debug::LegacyDispatcher` 实测：

| 验证点 | 输入 | 预期 | 实际 |
| --- | --- | --- | --- |
| 库存不足 | S1=3, S2=5；O1(2) 后 O2(6) | O2 拒绝，S2 保持 5、idle | `accepted=no, insufficient stock`，S2=5、idle |
| 库存恰好相等 | S1=3, S2=5；O1(3) | S1 接受，库存 0、busy | `accepted=yes, station=S1`，S1=0、busy |
| 忙碌站点跳过 | O1(1) 后 O2(4) | S1 跳过，S2 接受，库存 1 | `accepted=yes, station=S2`，S2=1、busy |

补充：数量 0 / -2 被拒绝且无副作用；两台都 busy 时拒绝 O3；首空闲站库存不足即拒绝，不扫描后续站。
