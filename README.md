# wpsrecorder 屏幕录制工具

金山企业课个人大作业：Windows 桌面录屏、声音录制、预览剪辑、字幕及离线旁白。

**B1–B6 基础版已通过本机用户验收。产品行为规范已交接 OpenSpec。**
基础 MVP 为完整 B1-B6；全部六项进阶都在交付范围。输出支持 MP4、MOV、AVI、FLV，
WAV 作为纯音频导出。AI 采用离线中文识别和用户输入旁白稿的本地语音合成，模型随交付准备。

## 阅读入口

| 内容 | 唯一入口 |
|---|---|
| 当前阶段、授权、未完成项 | [项目状态](PROJECT_WORKFLOW.md) |
| 基础版产品规范、测试对应与验证 | [OpenSpec 交接](docs/handoff.md) |
| 原始课程需求、已确认的进阶范围 | [冻结的 Spec Kit 需求](specs/001-recording-mvp/spec.md) |
| 模块、库、进程与数据流 | [历史架构与计划](specs/001-recording-mvp/plan.md) |
| 选型依据、风险探针 | [研究与决策](specs/001-recording-mvp/research.md) |
| 数据与会话状态 | [数据模型](specs/001-recording-mvp/data-model.md) |
| 命令及状态格式 | [CLI 产品规范](openspec/specs/command-line/spec.md) |
| 要做什么测试、现在是否运行 | [验收与需求映射](docs/acceptance.md) |
| 交接前任务记录 | [冻结的任务清单](specs/001-recording-mvp/tasks.md) |
| 环境、初始化命令与检查结果 | [初始化验证报告](docs/bootstrap-verification.md) |
| Phase 8 基础版使用与验收 | [本机走查与独立 Windows 验收](docs/build-phase8.md) |
| Phase 7 构建、分发与恢复 | [阶段构建入口](docs/build-phase7.md) |
| Phase 1历史构建与复核 | [已验收阶段入口](docs/build-phase1.md) |
| 本地依赖版本、来源与哈希 | [依赖锁](docs/dependencies.lock.json) |
| OpenSpec 续作与验证 | [交接与复跑](docs/handoff.md#后续维护) |
| 工程原则 | [工程宪法](.specify/memory/constitution.md) |

## 开始与交付

当前可复跑四种有声视频录制、内置播放、裁剪拆分合并和 WAV 纯音频导出。阶段进度和采集限制见项目状态。
当前产品行为由 `openspec/specs/` 管理。原 Spec Kit 产品文档已冻结，工程宪法继续有效。

本目录是独立开发仓库。课程源码交付结构为 ClassExamProject/wpsrecorder，
最终源码工程和构建文件位于 src/，文档位于 docs/；根 ReadMe 大小写差异在 Windows 上不重复创建。
GUI 必须名为 wpsrecorder.exe，CLI 必须名为 wpsrecorder_cli.exe。
内部运行/评测目录 bin/ 及交付 ZIP 的 exe_cli/ 均为产物，不进入源码 Git。
本地基础 ZIP 含运行库与经用户授权的 6 秒纯色窗口实录，详见 [安装与分发](docs/packaging.md)。
截止日期按课程文件为 12 月 12 日；本项目按 2026 年课程规划，不代表已核实学校提交系统。
