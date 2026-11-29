# Operation and verification

命令均从仓库根目录执行。

## 本地构建与测试

```bash
./tools/check.sh
cmake -S . -B build
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
./build/public_tests
./build/core_demo
python3 tools/validate_structure.py
```

实测：`public_tests` → `PUBLIC 2/2`；`core_demo` → `AIM OOP CW2 1.0`；`validate_structure` → `Structure OK`。Windows 下可执行文件带 `.exe` 后缀。

## Q4 调试程序运行说明

```bash
./build/debug_task
```

修复前 `S1 no -1 yes 0`，修复后 `S1 no 5 yes 0`。五个字段依次是：O1 分配站点、O2 是否接受、S2 剩余库存、O3 是否接受、S1 最终库存。

## ROS 2 构建与运行

Ubuntu 24.04 + ROS 2 Jazzy：

```bash
source /opt/ros/jazzy/setup.bash
cd ros2_ws
colcon build --symlink-install
source install/setup.bash
ros2 launch warehouse_dispatch warehouse_demo.launch.py
```

## ROS 2 预期输出对照

| 输入事件 | 预期输出 |
| --- | --- |
| `ORDER O1 SKU-A 1` | `ACCEPT O1 S1` |
| `ORDER O2 SKU-A 1` | `ACCEPT O2 S2` |
| `ORDER O3 SKU-A 2` | `REJECT O3` |
| `COMPLETE O1` | `COMPLETE O1` |
| `ORDER O4 SKU-A 3` | `REJECT O4` |
| `WAIT 1` | `WAITED 1` |

六条按序出现，随后两个节点自动退出。

## 故障排查

- `colcon` / `ros2` 找不到：同一 shell 中依次执行 `source /opt/ros/jazzy/setup.bash` 与 `source install/setup.bash`；新开终端需重新执行。
- launch 后节点未退出：另开终端用 `ros2 node list` 查残留，`ros2 topic echo /dispatch_results` 看打印出几条以反过来排查问题；确认后用 `pkill -f warehouse_` 清理。
