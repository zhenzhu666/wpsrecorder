# wpsrecorder 屏幕录制工具

金山企业课个人大作业：Windows 桌面录屏、声音录制、预览剪辑、字幕及离线旁白。

**当前仅有初始化和规划材料，没有产品源码、可执行文件或功能测试结果。**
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
| 续作、未来运行检查、恢复入口 | [复用与运行入口](specs/001-recording-mvp/quickstart.md) |
| 工程原则 | [工程宪法](.specify/memory/constitution.md) |

## 开始与交付

尚无可运行程序；quickstart 中的产品构建、录制、导出命令均是未来实施后的验收步骤。
现在不得运行 speckit-implement。后续按任务清单逐项测试后实施，保持每个增量可验证。
MVP 验证后才交接 OpenSpec；当前未初始化 OpenSpec，也没有冻结 Spec Kit。

本目录是独立 Git 仓库，不嵌入现有学校仓库。源码交付结构为 ClassExamProject/wpsrecorder，
最终源码工程和构建文件位于 src/，文档位于 docs/；根 ReadMe 大小写差异在 Windows 上不重复创建。
GUI 必须名为 wpsrecorder.exe，CLI 必须名为 wpsrecorder_cli.exe。
内部运行/评测目录 bin/ 及交付 ZIP 的 exe_cli/ 均为产物，不进入源码 Git。
ZIP 另含 sample/ 下至少一段不超过三分钟的真实录制样片；真实样片录制要在授权后安排。
截止日期按课程文件为 12 月 12 日；本项目按 2026 年课程规划，不代表已核实学校提交系统。
