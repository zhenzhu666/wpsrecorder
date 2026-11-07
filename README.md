# wpsrecorder 屏幕录制工具

金山企业课个人大作业：Windows 桌面录屏、声音录制、预览剪辑、字幕及离线旁白。

**Phase 1已由用户验收通过；当前推进Phase 2的参数、会话状态和文件保护基础库，尚无录屏产品。**
探针 EXE 不是 wpsrecorder.exe / wpsrecorder_cli.exe，不具备录屏功能。
基础 MVP 为完整 B1-B6；全部六项进阶都在交付范围。输出支持 MP4、MOV、AVI、FLV，
WAV 作为纯音频导出。AI 采用离线中文识别和用户输入旁白稿的本地语音合成，模型随交付准备。

## 阅读入口

| 内容 | 唯一入口 |
|---|---|
| 当前阶段、授权、未完成项 | [项目状态](PROJECT_WORKFLOW.md) |
| 产品需求、MVP、全部进阶 | [原生 Spec Kit 需求](specs/001-recording-mvp/spec.md) |
| 模块、库、进程、数据流与阶段计划 | [架构与计划](specs/001-recording-mvp/plan.md) |
| 选型依据、风险探针 | [研究与决策](specs/001-recording-mvp/research.md) |
| 数据与会话状态 | [数据模型](specs/001-recording-mvp/data-model.md) |
| 命令及状态格式 | [CLI 契约](specs/001-recording-mvp/contracts/cli.md) |
| 要做什么测试、现在是否运行 | [验收与需求映射](docs/acceptance.md) |
| 后续实施任务 | [任务清单](specs/001-recording-mvp/tasks.md) |
| 环境、初始化命令与检查结果 | [初始化验证报告](docs/bootstrap-verification.md) |
| 当前Phase 2构建与复核命令 | [阶段构建入口](docs/build-phase2.md) |
| Phase 1历史构建与复核 | [已验收阶段入口](docs/build-phase1.md) |
| 本地依赖版本、来源与哈希 | [依赖锁](docs/dependencies.lock.json) |
| 续作、未来运行检查、恢复入口 | [复用与运行入口](specs/001-recording-mvp/quickstart.md) |
| 工程原则 | [工程宪法](.specify/memory/constitution.md) |

## 开始与交付

当前可以构建并运行依赖探针与Phase 2基础测试；录制、GUI/CLI及剪辑仍是未来验收步骤。
本轮仅执行T003-T004，结束后交用户阶段验收；不得进入Phase 3或运行剩余实现任务。
MVP 验证后才交接 OpenSpec；当前未初始化 OpenSpec，也没有冻结 Spec Kit。

本目录是独立 Git 仓库，不嵌入现有学校仓库。源码交付结构为 ClassExamProject/wpsrecorder，
最终源码工程和构建文件位于 src/，文档位于 docs/；根 ReadMe 大小写差异在 Windows 上不重复创建。
GUI 必须名为 wpsrecorder.exe，CLI 必须名为 wpsrecorder_cli.exe。
内部运行/评测目录 bin/ 及交付 ZIP 的 exe_cli/ 均为产物，不进入源码 Git。
ZIP 另含 sample/ 下至少一段不超过三分钟的真实录制样片；真实样片录制要在授权后安排。
截止日期按课程文件为 12 月 12 日；本项目按 2026 年课程规划，不代表已核实学校提交系统。
