# Implementation Plan: wpsrecorder 基础 MVP

**Branch**: `main` | **Date**: 2026-11-07 | **Spec**: [spec.md](spec.md)

**Input**: `specs/001-recording-mvp/spec.md`，特性目录与 Git 分支独立。

**Status**: Phase 1已用户验收通过，用户现仅授权Phase 2 T003-T004；后续阶段等待验收与指令。具体步骤在 [tasks.md](tasks.md)。

## Summary

完整 B1-B6 为 MVP。先合成输入→编码封装→文件，再接原生采集、统一控制、播放剪辑和安装。
GUI/CLI 共用独立后台录制引擎；原始帧不跨进程。录后任务独立且串行，录制期间不运行 AI/转码重任务。
基础通过后交接 OpenSpec，再完成全部进阶与维护恢复演练。

## Technical Context

**Language/Version**: C++17、MSVC x64；本机编译器文件版本 19.44.35229.0，尚未构建产品。

**Primary Dependencies**: Qt 5.15.11 Core/Gui/Widgets/Network/Multimedia；Windows SDK 10.0.26100.0；项目内FFmpeg n9.0.2-47-gb204e94e90-20261106共享包，版本/文件哈希见docs/dependencies.lock.json。WGC/WASAPI实际采集未验证。语音候选sherpa-onnx及模型仍未准备。

**Storage**: 显式 INI、媒体文件、最小编辑 JSON、SRT，无数据库；测试输入/产物在 work/。

**Testing**: 已有 GoogleTest 1.14.0、CTest、Python 标准库驱动、ffprobe、FFmpeg 全解码及人工听看/UI 核对；产品测试未写未运行。

**Target Platform**: Windows 10 1903+ / Windows 11 x64，最低承诺版本需实测；当前工具报告 10.0.26300，不代表跨系统通过。

**Project Type**: 原生 desktop-app + CLI。

**Performance Goals**: 默认 1920x1080/30fps，至少十分钟稳定；量化门槛见 [验收](../../docs/acceptance.md)，尚未实测/冻结。

**Constraints**: 独立完成、不套录屏产品、不改全局配置、合成输入、五格式均保留。

**Scale/Scope**: 同一用户登录会话内同时一场录制，录后任务串行；不默认承诺多会话并发或多屏联合录制。

## Constitution Check

| 闸门 | 设计符合性 | 运行状态 |
|---|---|---|
| 单一规范 | 当前 Spec Kit，MVP 后一次性交接 | 交接未执行 |
| 范围和数据 | 旧仓库/启动包只读；不录真实资料 | 本轮只初始化与文档 |
| 测试先行 | 每项非平凡逻辑先失败测试 | 产品测试未运行 |
| 简单闭环 | 无云平台、数据库、插件框架 | 功能未实现 |
| 恢复 | 代码/输入分别保护，隔离恢复 | 尚未演练 |
| 验收分离 | 唯一状态文件，候选指标不当承诺 | 用户验收待确认 |

研究前及设计后均未发现未解释的宪法冲突；该结论仅针对文档。

## Project Structure

### Documentation (this feature)

当前目录含 spec.md、plan.md、research.md、data-model.md、contracts/cli.md、quickstart.md、tasks.md。
验收映射只维护 docs/acceptance.md，持续状态只维护根 PROJECT_WORKFLOW.md。

### Source Code (repository root)

以下为整体布局：目前已建立探针工程及Phase 2的options/session/output_file基础实现，其余产品能力仍待后续阶段：

```text
src/
  CMakeLists.txt
  gui/          主界面、选区、悬浮条、编辑交互
  cli/          参数、本机控制、后台工作模式
  recording/    会话、时钟、采集、合成、编码封装
  media/        预览、剪辑、字幕和导出
  speech/       离线 ASR/TTS（MVP 后）
  support/      配置、指标、错误、文件保护
tests/
  unit/         状态、时钟、输入与区间验证
  contract/     CLI 命令、JSON、退出码
  integration/  合成闭环、原生采集、导出、失败注入
  acceptance/   长录制、UI、干净系统、交付
docs/           设计、构建运行、验收
work/           本地输入、构建、依赖、证据、恢复，忽略
bin/            评测程序及依赖，忽略
delivery/       ZIP 暂存，忽略
```

**Structure Decision**: 一个工程按职责分模块，不预拆大量动态库。工程及构建文件位于 src/。
课程示例另列 docs/CMakeLists.txt；若需该入口，在构建增量提供薄转发，不复制两套构建逻辑。

## 模块与库

| 模块 | 职责 | 库/平台 |
|---|---|---|
| GUI | B4、选区、设置、编辑、悬浮条 | Qt Widgets |
| 会话 | GUI/CLI 统一控制、计时、暂停、倒计时、单实例 | Qt Core/Network、Windows 单调时钟 |
| 画面采集 | 显示器、窗口、矩形裁剪 | WGC、D3D11；不把桌面裁剪冒充窗口采集 |
| 音频 | mic/system/mix、时间映射、重采样与混音 | WASAPI、swresample、avfilter |
| 合成 | 缩放、鼠标、画笔、画中画、截图 | Qt Gui/QPainter、Qt Multimedia、swscale |
| 编码封装 | 帧/包、PTS/DTS、交织、收尾 | avcodec、avformat、avutil |
| 预览 | 四种自产视频及字幕覆盖 | 已依据R2选择FFmpeg解码+Qt输出；Phase 1仅证明解码/定位/图像交接，完整播放后续实施 |
| 剪辑导出 | 精确区间、统一参数后合并、混音、烧录 | 共用 FFmpeg 处理与文件保护 |
| 字幕/语音 | SRT 编辑、VAD/ASR、输入文本 TTS | Qt 数据模型、sherpa-onnx C/C++ 接口及模型 |
| 支持/交付 | INI、指标、错误、安装依赖 | QSettings、Windows 统计、windeployqt；安装器待核对 |

## 进程与数据流

```mermaid
flowchart LR
    GUI[GUI] --> IPC[本机控制]
    CLI[CLI] --> IPC
    IPC --> Session[会话与统一时钟]
    Session --> Video[画面采集与合成]
    Session --> Audio[声音采集与混音]
    Video --> Queue[有界缓冲]
    Audio --> Queue
    Queue --> Encode[编码与封装]
    Encode --> File[录制文件]
    GUI --> Job[录后任务进程]
    File --> Job
    Job --> Export[剪辑 字幕 配音成品]
```

- 对外交付两个 EXE；CLI 内部工作模式承载后台录制和录后任务，无需第三个用户 EXE。
- QLocalServer/QLocalSocket 只传命令/状态，限制当前用户；加同会话单实例保护，不能仅凭监听成功判断唯一。
- --start 在后台确认录制后成功；--stop 在文件收尾后成功；--status 指标来自录制进程。
- 画面、音频读取与编码写入分工，有界队列防止无限内存；过载如实计数，不用补帧掩盖实际停顿。
- 单调时钟映射音视频时间；暂停同步切除两条时间线；漂移补偿用已知信号验证。
- 摄像头、笔迹、鼠标在编码前合成，GUI 坐标映射目标内容，不假定悬浮层会自动被采集。
- AI/剪辑任务串行，录制时不运行重任务；取消不破坏原文件。

## 格式与文件完整性

| 格式 | 初选编码组合，探针后锁定 | 用途 |
|---|---|---|
| MP4 | H.264 + AAC | 默认录制/视频导出 |
| MOV | H.264 + AAC | 录制/视频导出 |
| AVI | MPEG-4 Part 2 + PCM | 录制/视频导出 |
| FLV | H.264 + AAC | 录制/视频导出 |
| WAV | PCM，无视频轨 | 有音轨素材的纯音频导出 |

无声模式不强造音轨。格式与扩展名一致，不用改后缀假冒转换。
固定依赖版本、构建选项、哈希和许可资料，不假定 FFmpeg 自带所有编码器。
不覆盖源文件/旧成品；未完成文件不报成功。探针验证分片中间文件恢复和正常停止整理成兼容成品。
磁盘失败无法保证未写入数据存在，但必须失败返回、保护旧文件、说明中间文件状态。

## 选择与备选

- 已选独立后台进程；进程内双入口更少通信但容易分裂会话，未采用。
- 已选 Qt 5.15.11；不擅自迁移 Qt 6。
- 已选 FFmpeg 库，不以 QMediaRecorder 或命令拼接替代核心链路。
- 已选本地 AI；sherpa-onnx 为统一识别/合成候选，型号和资源待探针，无云账号/训练。
- 四格式Qt原生探针未通过，已选FFmpeg解码+Qt输出；保留Qt探针仅作诊断证据，不作为产品的第二套播放后端，不安装全局解码包。
- 窗口画布固定、缩放等比适配；最小化提示暂停，恢复后用户继续；关闭目标安全结束。此为工程默认策略。
- 摄像头/标注先 CPU 合成，实测必要才增加 GPU 合成/硬件编码。
- 字幕先 SRT 和中文文本渲染，预览/烧录共用数据及排版，不扩展专业特效系统。

## 阶段与停止点

S0 本轮：初始化、宪法、需求、设计、验收、未执行任务；检查和本地提交后停止。
S1：依赖/格式/播放/采集探针；合成闭环，再接干净测试画面。
S2：音频、CLI/GUI、范围与时间线。
S3：播放剪辑、五格式、设置截图、稳定性与安装；B1-B6 全回归。
S4：MVP 通过才交接 OpenSpec，保留代码/输入及规范基线检查点。
S5：OpenSpec 分组交付 AR-001..006、严格校验、原生归档。
S6：相关小维护、隔离配对恢复和交付材料。
S7：用户统一验收，明确确认后标通过并停止。

## Complexity Tracking

无宪法豁免。后台进程来自 CLI 持续会话要求；语音运行时来自全部进阶及离线要求。
