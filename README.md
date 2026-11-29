# AIM 2627 C++ OOP Coursework 02

仓库拣货机器人任务分配系统。全部任务规格见 [Problem.pdf](Problem.pdf)，本 README 只负责本地启动。

```bash
cmake -S . -B build
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
./build/debug_task
```

## 修改范围

- 可以修改：`include/`、`src/`、`README.md`、`docs/`。
- 不要修改：`tests/`、`tools/`、`.github/`、`CMakeLists.txt`、`Problem.pdf`。
- `src/debug/main.cpp` 是 Q4 的独立调试任务；不要通过绕开缺陷的输出方式得分。

## ROS 2 演示

ROS 2 部分在 `ros2_ws/` 中独立构建，复用 `include/` 和 `src/` 的核心实现。课程使用 ROS 2 Jazzy，演示不依赖硬件。命令见题面 Q2。

## 文档交付

在 `docs/README.md` 和 `docs/DESIGN.md` 中完成 Q5。初始文件只是提示骨架，正式要求以题面为准。

## Agent 会话归档

允许并鼓励合理使用 AI 辅助开发，但必须保留可核对的过程记录。参照 Python CW 与 C++ Assessment 01，本作业使用 Agent Session Commit（AgentLedger）v0.1.5。

在个人学生仓库根目录配置，不要在教师完整目录或其他项目中安装：

```bash
python -m venv .venv-agent-session-commit
source .venv-agent-session-commit/bin/activate
python -m pip install --index-url https://pypi.org/simple 'agent-session-commit[pre-commit]==0.1.5'
agent-session-commit install --pre-commit
agent-session-commit status
```

每次正常 `git commit` 后，post-commit hook 会把新增 AI 会话打包到 `.agent-sessions/bundles/` 并 amend 到同一提交。`.agent-sessions/bundles/` 必须提交；`.agent-sessions/source/` 与 `.venv-agent-session-commit/` 已忽略。没有使用 AI 时，在 README 末尾明确声明并提供开发记录。

提交前检查：

```bash
git rev-parse HEAD
git show --stat HEAD -- .agent-sessions/
```

## AI 使用与开发过程（你来写）

声明是否使用 AI；如使用，说明工具、帮助范围、哪些建议未采用、如何验证结果，并说明 `.agent-sessions/bundles/` 中的归档位置。未使用则明确声明并提供可核对的开发记录；记录不完整时如实说明原因。

声明：使用AI工具Workbuddy。
帮助范围：生成q1-5的教程，回答作业中牵扯到的关于知识点的问题,代码写完提交前的最后检查，以及处理提交时产生的问题。
说明：生成教程并不代表我全部按照他的教程来，教程用于帮助我学习补充自己不知道的知识点，并提供给我一个大致的框架。

如何验证结果：一般会在提交前让他帮我测试一遍，以及提交后CI的反馈也是验证结果的一个途径。

Q1：做题顺序：cli.cpp > trace.cpp > domain.cpp > policy.cpp > scheduler.cpp
Q2：做题顺序：simulator_node.cpp > dispatcher_node.cpp
Q3提醒我们解题时需要注意的地方
Q4见DESIGN.md

会话归档位置与复核方式：
归档工具为 Agent Session Commit 0.1.5，.pre-commit-config.yaml 保持模板原样未修改。
本机 WorkBuddy 的自动收集不可用，原因已定位：0.1.5 把 workbuddy 交给 CodeBuddy 适配器处理
（adapters/qoder_codebuddy.py 的 _verified_header，qoder=False 分支），它只读会话 .jsonl
的首行，要求首行 type 属于 session_meta / user / assistant / progress 且带顶层 cwd
字段。WorkBuddy 的首行是一条 type: "message" 的用户消息记录，不含 cwd；cwd 要到第 3 行
的 ai-title 记录才出现。因此本机 ~/.workbuddy/projects 下的候选会话（截至 2026-11-28 共 19 个，
其中属于本仓库 2 个）全部被判为 unverifiable，agent-session-commit status 显示
Project session files found: 0。
按课程说明"未支持的 IDE 应按工具支持的格式导出实际会话并选择 Custom 来源"，改用 custom 来源：
- 导出脚本：export_workbuddy_session.py（仓库外，不提交）；它只导出 cwd 与本仓库根
完全一致的会话，生成带 YAML frontmatter 的 .md。
- 原始导出目录：.agent-sessions/source/（已被 .gitignore 忽略，不进入公开仓库）。
- 归档产物：.agent-sessions/bundles/，随提交入库。
- 仓库本地 git 配置已绑定该来源：agent-session.agent=custom、
agent-session.source=<仓库根>\.agent-sessions\source、agent-session.workdir=<仓库根>。
复核命令：
git show --stat <FIRST_ARCHIVE_SHA> -- .agent-sessions/
git log --oneline -5
应能看到 .agent-sessions/bundles/<BUNDLE_FILE>.tar.gz 位于提交 <FIRST_ARCHIVE_SHA> 中
（该提交的 SHA 因 post-commit hook amend 归档而改变，最终提交号以 git rev-parse HEAD 为准）。
