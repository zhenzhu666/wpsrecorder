# Tasks: wpsrecorder 基础 MVP

**Input**: 本目录 spec.md、plan.md、research.md、data-model.md、contracts/cli.md；测试矩阵在 ../../docs/acceptance.md。

**Prerequisites**: Phase 1 和 Phase 2 已明确通过用户验收。用户已验收 T009 并开始 Phase 4 T010–T013，阶段技术结果与用户验收分别记录。

**Tests**: 用户要求 TDD。每个非平凡实现必须先运行前置测试确认失败，再最小实现、回归、记录命令与结果、小增量提交。
任务采用 checkbox、连续 T 编号、故事标签和确切文件。

## 按 Phase 承接与验收

用户选择以 Phase 为推进单位。接到某个 Phase 的开始指令后，在该阶段内连续完成多个 T，遵守依赖和先测试后实现，不逐 T 请求确认。
每阶段结束都回头核对已完成内容和既有能力，不直接进入下一阶段。流程为：

1. 核对该 Phase 的范围、前置阶段结果及验收依据。
2. 按依赖逐项红绿测试、实施及记录；独立的小增量验证后可本地提交。
3. 回查需求覆盖、接口衔接、边界/异常和数据保护，跑本阶段检查及已有能力的回归。
4. 有失败先在本阶段修复并重验；无法完成则如实记失败/未运行，不勾完成或越阶段。
5. 提交阶段验收包：完成的T、演示/审查入口、实际验证命令和证据、回归结果、遗留项、本地提交。项目状态只写 PROJECT_WORKFLOW.md。
6. 停在本阶段，等待用户阶段确认；确认后再按指令推进下一 Phase。阶段确认不替代最终统一验收。

| 阶段 | 任务 | 阶段结束回查重点 |
|---|---|---|
| Phase 1 | T001-T002 | 依赖/哈希与五格式、播放探针结果，最小工程可构建；构建空壳不算录屏完成 |
| Phase 2 | T003-T004 | 非法输入拒绝、状态迁移、单会话及不覆盖文件 |
| Phase 3 | T005-T009 | 合成闭环、CLI控制、干净测试画面采集；回归Phase 2 |
| Phase 4 | T010-T013 | 音源/同步、暂停倒计时、GUI与CLI同会话；回归已有录制 |
| Phase 5 | T014-T016 | 选区/窗口/DPI/指针、截图及配置；回归全屏和时间线 |
| Phase 6 | T017-T021 | 四视频与纯音频WAV、内置播放、剪辑顺序与源文件保护；录制回归 |
| Phase 7 | T022-T027 | 异常、长录制、反复启停、安装和交付；完整B1-B6回归 |
| Phase 8 | T028-T030 | MVP证据完整、OpenSpec基线与映射、冻结哈希、严格校验和功能回归 |
| Phase 9A / 9B / 9C | T031 / T032 / T033 为路由 | 分别验收录制增强、字幕、配音，每组在OpenSpec生成多个具体任务；不一次打包所有进阶 |
| Final Phase | T034-T036 | 小维护、隔离恢复、完整功能回归及用户统一验收 |

Phase 9 的三个路由在交接前明确；交接后以 OpenSpec 的增量规范和任务承接阶段验收，不回写冻结的本文件。
Phase 与产品里程碑不自动等同，远程推送仍遵循项目既有的完整里程碑条件。
当前处于 Phase 8。基础版已通过本机用户验收，工程交接待完成。阶段证据见 docs/acceptance.md。

## Phase 1: Setup

- [x] T001 在 work/dependencies/ 固定本项目依赖和来源哈希，完成R1/R2格式及播放探针，将实际版本与结果写入 docs/bootstrap-verification.md，不改旧安装。
- [x] T002 建立 src/CMakeLists.txt 和 tests/CMakeLists.txt 的最小C++17/Qt/FFmpeg/GoogleTest构建入口，CTest空壳不能算功能；构建及检查输出保存 work/runs/。

Phase 1用户阶段验收已明确通过，并接受FFmpeg解码+Qt输出；Qt原生探针负向结论仍保留，依赖探针成功不代表完整播放器通过。

## Phase 2: Foundational

- [x] T003 先在 tests/unit/options_test.cpp 写非法尺寸/帧率/路径/冲突格式拒绝测试并确认失败；在 tests/unit/session_test.cpp 写并发开始仅一次成功和状态迁移测试。
- [x] T004 在 src/recording/options.h、src/recording/session.h、src/support/output_file.cpp 实现 data-model.md 的 RecordingOptions、RecordingSession 约束和不覆盖文件规则，运行T003及旧文件哈希检查。

技术验证与阶段回归见 docs/bootstrap-verification.md 的 Phase 2 章节。用户在恢复 Phase 3 时明确验收通过。

## Phase 3: User Story 1 - 最薄录制闭环 (P1)

目标：合成输入先证明处理链路，再接干净桌面的原生采集；不是完整MVP。

- [x] T005 [US1] 在 tests/integration/test_recording.py 写10秒合成画面→MP4检查，断言已知帧序列、可全解码和正确参数；在尚无引擎时确认失败。
- [x] T006 [US1] 在 src/recording/encoder.cpp、src/recording/muxer.cpp 实现 send-frame/receive-packet、时间基换算、交织和排空收尾，使用合成帧通过T005，保存依赖版本与输入/输出哈希。
- [x] T007 [US1] 在 tests/contract/test_cli.py 写版本、定时录制、后台start/status/stop、空闲JSON、冲突参数和非零错误测试，依据 contracts/cli.md 断言并先确认失败。
- [x] T008 [US1] 在 src/cli/main.cpp、src/cli/control_channel.cpp 连接统一会话和后台工作模式，通过T007；验证CLI stdout不混日志、指标来自worker，客户端结束不停止录制。
- [x] T009 [US1] 在 tests/integration/test_capture.py 写干净测试窗口内容/动态帧检查，失败后于 src/recording/video_capture.cpp 接入WGC全屏，验证R3及AC-01，不采集未授权桌面。

T009 按用户确认的本机正式 CLI 选择器路径完成技术验收。实录和核心回归通过。程序式采集仍被 Windows 拒绝（`0x80070005`），其他 Windows 版本和 DPI 的 R3 兼容性未验证。用户已明确确认 T009 按选择器授权口径验收通过。

## Phase 4: User Story 2 - 声音和时间线 (P1)

独立检查：AC-03、AC-06及录制回归。

- [x] T010 [US2] 在 tests/unit/timeline_test.cpp、tests/integration/test_audio.py 写双音/闪光、none/mic/system/mix、暂停3秒不入成品、设备失效与静音测试，先确认失败。
- [x] T011 [US2] 在 src/recording/audio_capture.cpp、src/recording/audio_mixer.cpp 接入WASAPI与重采样混音，单调时钟映射，运行T010并记录起中终同步实测及R4结果。
- [x] T012 [US2] 在 src/recording/session.cpp 完成0/3/5秒倒计时、有效时长和暂停切除；以AC-06验证10秒有效内容不含3秒暂停，不用墙钟累计。
- [x] T013 [US2] 先在 tests/acceptance/gui.md 写AC-04及关闭/异常退出后CLI接管步骤；在 src/gui/main_window.cpp 连接共享会话、状态计时、停止定位及关闭决策，不生成第二场录制。

Phase 4 已完成合成音视频及 GUI/CLI 代表验证。R4 已补测 10 分钟合成混音，真实麦克风和系统回环短测通过，真实双路混音和实际录屏的长时间同步待实测。用户已确认 Phase 4 验收通过。

## Phase 5: User Story 3 - 范围、截图、设置 (P1)

独立检查：AC-05、AC-07。

- [x] T014 [US3] 在 tests/acceptance/capture.md 写移动/缩放/DPI/选区/最小化/关闭预期，先记录失败；在 tests/unit/coordinates_test.cpp 写坐标变换断言。
- [x] T015 [US3] 在 src/recording/video_capture.cpp、src/gui/region_selector.cpp 实现窗口/区域及明示异常策略，在 src/recording/compositor.cpp 校正光标位置，通过T014。
- [x] T016 [US3] 在 tests/acceptance/settings.md 先写截图/重启/同名保护检查；在 src/support/settings.cpp、src/recording/screenshot.cpp 实现显式INI与截图，通过AC-07。

Phase 5 完成 T014–T016 代表性技术验证。真实窗口选择器录制通过，合成测试覆盖选区、截图和设置。程序式 WGC 权限限制仍在，用户已确认 Phase 5 验收通过。

## Phase 6: User Story 4 - 播放、剪辑、五格式 (P1)

独立检查：AC-02、AC-08、AC-09；源文件哈希不变。

- [x] T017 [US4] 在 tests/integration/test_formats.py 写四视频录制/导出与WAV无视频轨断言、无音轨WAV报错，先失败；结果矩阵保存在 work/runs/formats/。
- [x] T018 [US4] 在 src/recording/format_profile.cpp、src/media/export_job.cpp 支持plan.md的格式组合和完整收尾/恢复路径，逐格式全解码，不将MP4结果外推，通过T017。
- [x] T019 [US4] 在 tests/acceptance/player.md 先写四格式播放/seek/音量/0.5-1-2倍速/全屏检查；依据R2在 src/media/player.cpp 只保留选定的一套后端，通过AC-08。
- [x] T020 [US4] 在 tests/unit/edit_ranges_test.cpp、tests/integration/test_editing.py 写[2,8)裁剪、[0,5)/[5,10)拆分、逆序合并、混参数/缺音轨/非法区间测试，确认失败。
- [x] T021 [US4] 在 src/media/editor.cpp、src/media/export_job.cpp 实现区间验证、时间归零、参数规范化与另存，在 src/gui/editor_widget.cpp 接入操作，通过T020及播放器回归。

Phase 6 代表性验证覆盖四视频录制、五格式导出、内置播放器和三种剪辑。原始证据在 work/runs/formats/ 和 work/runs/phase6/，用户已确认 Phase 6 验收通过。

## Phase 7: User Story 5 - 稳定、安装与基础交付 (P1)

独立检查：AC-10..14，完整B1-B6回归。

- [x] T022 [US5] 在 tests/integration/test_failures.py 写同名/只读/磁盘写失败、设备占用、并发开始、通信超时、GUI崩溃后接管及残留标记测试，先确认失败。
- [x] T023 [US5] 在 src/support/output_file.cpp、src/cli/control_channel.cpp、src/recording/session.cpp 修复失败清理和可恢复收尾，运行T022及逐格式中断矩阵，保护原始输入。
- [x] T024 [US5] 在 tests/acceptance/soak.md 固定1080p30至少600秒和20次启停检查，先记录当前证据缺口；测量帧标记、冻结、CPU/RAM趋势并在 docs/acceptance.md 冻结有依据的门槛。
- [x] T025 [US5] 在 src/recording/queue.h 及实际瓶颈所属文件实施测量证明必要的有界队列/性能修复，重复T024；不为未来预写GPU层。
- [x] T026 [US5] 在 tests/acceptance/package.md 先写干净系统安装与四格式操作步骤；在 src/CMakeLists.txt 和 docs/packaging.md 准备本地部署依赖及安装器说明，完成R8a基础部分，不以进阶模型阻塞MVP，不修改全局PATH。
- [x] T027 [US5] 在 tests/acceptance/delivery.md 检查src/docs/README、bin和delivery/exe_cli命名、模型/二进制/样片不入Git；授权真实采集后生成<=180秒sample，记录实际结果。

Phase 7 已完成 T022–T027 的代表性验证。测量未显示需要增加有界队列，未引入队列。安装使用本机干净 PATH，独立干净 Windows 的 R8a 外部复测移至 Phase 8。用户已明确验收 Phase 7。

## Phase 8: MVP 交接闸门

T028 的基础强化按 [Phase 8 基础模块强化计划](../../docs/phase8-hardening-plan.md) 分批完成，再核对整个基础版的验收证据。

- [x] T028 汇总 docs/acceptance.md 的 B1–B6 证据、未运行或失败项及输入哈希。用户于 2026-11-21 确认本机走查作为本次验收，源码检查点为 `a44ab4d`。
- [ ] T029 MVP通过后原生初始化OpenSpec，将已验证行为写入 openspec/specs/，迁移需求-测试映射到有效规范引用，记录 specs/ 产品材料SHA256及冻结说明于 docs/handoff.md；宪法继续有效。
- [ ] T030 在 docs/handoff.md 记录OpenSpec严格校验和产品回归实际命令、结果；核实私有远程后按授权推送完整MVP里程碑，比较远程/本地SHA，不强推。

## Phase 9: User Stories 6-8 - 交接后的范围路由

以下不是在冻结Spec Kit下实施进阶的授权；交接完成后本清单成为历史，具体增量规范/测试/任务只由OpenSpec管理。

- [ ] T031 [US6] 交接后在 openspec/changes/ 建立AR-001..003的录制增强提案和独立测试任务，覆盖AC-15..17；执行增量规范→测试→实现→严格校验→原生归档。
- [ ] T032 [US7] 交接后在 openspec/changes/ 建立AR-004..005字幕提案和独立测试任务，覆盖AC-18/19/21及完整离线资源；不得回写冻结specs/。
- [ ] T033 [US8] 交接后在 openspec/changes/ 建立AR-006配音提案和独立测试任务，覆盖AC-20/21、两音色/速度/音量/混音和超长处理。

## Final Phase: 维护、恢复、统一验收

- [ ] T034 用OpenSpec完成一项实际项目小维护，将失败复现、修复、测试、严格校验和归档写入 docs/maintenance.md，不虚构故障凑步骤。
- [ ] T035 在 work/recovery/ 旧/新隔离目录配对代码和合成输入实际运行，在 docs/recovery.md 记录版本/哈希/命令与结果；不reset当前工作树。
- [ ] T036 整理 docs/run.md、docs/verification.md、docs/recovery.md 和 README.md 复用入口，完成全部验收矩阵并带用户统一验收；仅用户明确确认后更新 PROJECT_WORKFLOW.md 为通过并停止。

## Dependencies & Execution Order

T001→T002→T003/T004→US1→US2→US3→US4→US5→T028..030。
最薄闭环可演示但不叫完整MVP。US4可用固定合成文件独立测试；其他故事在已有最薄链路上增加能力，不破坏旧回归。
T031..033必须在OpenSpec交接后，以新规范生成可执行任务。T034..036在相关交付后执行。

## Parallel Opportunities

本轮没有并行实施。未来不同文件的失败测试可独立编写，但共享session/capture/export文件的实现顺序执行。
示例：US4区间单元测试和播放器人工脚本可独立准备；二者都依赖各自固定素材，不能互相假称通过。
本清单不自动授权派生代理或选择执行方式。

## Implementation Strategy

先验证核心输入→处理→输出，逐增量红绿测试及提交；保持失败现场与独立输入。
全部基础通过再交接，再做全部进阶；不能用规范校验代替功能，也不能勾选尚未运行的任务。
