# OpenSpec 基础版交接

2026-11-21，用户确认基础版 B1–B6 通过本机走查。功能检查点为 `a44ab4d`，交接前独立开发仓库检查点为 `9d126d4`，课程源码提交为 `ba08465`。此次规范交接未改变这版产品的 C++、构建工程或运行用例。

## T029 · 规范与测试映射

OpenSpec 1.15.0 使用原生命令 `openspec init --tools codex --no-animation --no-copilot-cloud` 初始化。Codex 工作流是仓库内生成的文件。六份 OpenSpec 规范从已验收的行为建立。旧条目 ID 用于追溯验收记录，后续产品行为以本表链接的 OpenSpec 要求为准。

| 旧需求 | 现行 OpenSpec 要求 | 回归用例或验证入口 |
|---|---|---|
| FR-001 · AC-01 | [主显示器录制](../openspec/specs/capture/spec.md#requirement-主显示器录制) | `phase3.synthetic_mp4`，[本机无选择器评测](build-phase8.md#任务书的无选择器-cli) |
| FR-002 · AC-01 | [视频参数和容器](../openspec/specs/encoding-and-audio/spec.md#requirement-视频参数和容器) | `phase3.synthetic_mp4`、`phase8.gui_settings`，[中文版码率实录](acceptance.md#phase-8-基础-mvp-闸门) |
| FR-003 · AC-02 | [视频参数和容器](../openspec/specs/encoding-and-audio/spec.md#requirement-视频参数和容器)、[WAV 纯音频导出](../openspec/specs/playback-and-editing/spec.md#requirement-wav-纯音频导出) | `phase6.formats`、`phase6.editing` |
| FR-004、FR-005、FR-006 · AC-03 | [声音来源与同步](../openspec/specs/encoding-and-audio/spec.md#requirement-声音来源与同步) | `phase4.audio_timeline`、`phase8.sync_calibration`，[本机混音与校准证据](acceptance.md#phase-8-补测记录) |
| FR-007 · AC-04 | [开始、监控、停止和定位](../openspec/specs/desktop-controls/spec.md#requirement-开始监控停止和定位) | `phase4.gui_session`、[GUI 验收](../tests/acceptance/gui.md) |
| FR-008、FR-009 · AC-05 | [指定窗口和区域](../openspec/specs/capture/spec.md#requirement-指定窗口和区域) | `phase5.capture_scope`，[采集验收](../tests/acceptance/capture.md)及 [GUI 区域实录](acceptance.md#phase-8-补测记录) |
| FR-010、FR-011 · AC-06 | [暂停、继续和可见倒计时](../openspec/specs/desktop-controls/spec.md#requirement-暂停继续和可见倒计时) | `phase4.audio_timeline`、`phase4.gui_session` |
| FR-012、FR-013 · AC-05、AC-07 | [鼠标指针和 PNG 截图](../openspec/specs/capture/spec.md#requirement-鼠标指针和-png-截图)、[可选范围和空闲截图](../openspec/specs/command-line/spec.md#requirement-可选范围和空闲截图) | `phase5.capture_scope`、`phase8.gui_settings`，[截图与设置](../tests/acceptance/settings.md) |
| FR-014 · AC-07 | [输出位置及持久设置](../openspec/specs/desktop-controls/spec.md#requirement-输出位置及持久设置) | `phase8.gui_settings`，[本机走查](build-phase8.md#本机集中走查) |
| FR-015 · AC-08 | [四种视频内置播放](../openspec/specs/playback-and-editing/spec.md#requirement-四种视频内置播放) | `phase6.playback`、[播放器验收](../tests/acceptance/player.md) |
| FR-016、FR-017、FR-018 · AC-09 | [裁剪、拆分及有序合并](../openspec/specs/playback-and-editing/spec.md#requirement-裁剪拆分及有序合并) | `phase6.editing`、[本机走查](build-phase8.md#本机集中走查) |
| FR-019、FR-020 · AC-10 | [基础命令和退出约定](../openspec/specs/command-line/spec.md#requirement-基础命令和退出约定)、[单行状态和会话资源指标](../openspec/specs/command-line/spec.md#requirement-单行状态和会话资源指标) | `phase3.cli_contract`、`phase4.gui_session`，[主屏 CLI 实录](acceptance.md#phase-8-补测记录) |
| FR-021 · AC-11 | [Windows x64 解压式交付](../openspec/specs/distribution/spec.md#requirement-windows-x64-解压式交付) | [解压并使用系统 PATH](../tests/acceptance/package.md)，[分发证据](acceptance.md#phase-8-补测记录) |
| FR-022 · AC-12 | [正常收尾和可诊断失败](../openspec/specs/encoding-and-audio/spec.md#requirement-正常收尾和可诊断失败) | `phase7.failures`、`phase8.gui_settings` |
| FR-023 · AC-13 | [连续录制和反复启停](../openspec/specs/encoding-and-audio/spec.md#requirement-连续录制和反复启停) | [600 秒合成与重复启停](../tests/acceptance/soak.md)，[实际结果和限制](acceptance.md#phase-8-基础-mvp-闸门) |
| FR-024 · AC-14 | [源码与交付文件](../openspec/specs/distribution/spec.md#requirement-源码与交付文件) | [交付检查](../tests/acceptance/delivery.md)、[课程仓库提交与本地分发包](../PROJECT_WORKFLOW.md) |

### Spec Kit 冻结

[冻结清单](spec-kit-frozen.json) 记录 `specs/001-recording-mvp/` 下八份原始文件的 SHA256，固定在交接前提交 `9d126d4` 的内容。旧任务清单保留当时的勾选状态，当前 T029–T030 以本页和项目状态为准。[工程宪法](../.specify/memory/constitution.md) 继续管理工程原则。原生 Spec Kit 脚本、模板和技能保持原样。

## T030 · 验证与私有备份

回归以通过本机用户验收的基础版为准。已知的本机程序式窗口捕获拒绝访问保留在全量结果中。此前 GUI 通过 Windows 选择器实录，CLI 无选择器主屏走 DXGI 实录均有证据。独立 Windows 本次未实测。

| 本机执行 | 实际结果 |
|---|---|
| `openspec validate --all --strict --no-interactive --json` | 原生 1.15.0，退出 0，6 份基线通过，无警告或活动变更 |
| 冻结和映射检查 | 8 份 Spec Kit 文档哈希与交接前 Git 文件一致，27 份原生文件未改动。24 项旧需求覆盖 18 项 OpenSpec 要求，映射的 CTest 名称和链接均已核对 |
| `cmake --build work/build-phase8 --config Release --parallel 1 -- /nr:false` | CMake 3.28.1、MSVC 19.44，退出 0 |
| `ctest --test-dir work/build-phase8 -C Release --output-on-failure` | 15/16，退出 8。唯一失败为 `phase3.wgc_test_window` 的本机 `0x80070005` |
| `ctest --test-dir work/build-phase8 -C Release --output-on-failure -E '^phase3\.wgc_test_window$'` | 15/15，退出 0 |

原生严格校验和本机已验收范围的回归通过。此次交接沿用 T028 的本机验收口径，保留程序式窗口捕获的失败证据。

运行日志、工具版本和退出码位于本地 `work/runs/phase8/handoff-20261121-110921/`。出于交付约定，录制和打包产物由本地单独保管。

### 私有 GitHub 核对

- 新建 [zhenzhu666/wpsrecorder](https://github.com/zhenzhu666/wpsrecorder) 时显式指定私有，GitHub 返回 HTTP 201。推送前以认证 API 确认归属为个人账号 `zhenzhu666`，`private=true`、`visibility=private` 且有推送权限。Git 仓库为空。
- 首次推送前沿里程碑提交检查 64 个提交和 542 个不同文件内容对象，未发现凭据、二进制、录像样片或临时目录。只推送所验证的开发历史。
- `git push origin HEAD:refs/heads/main` 成功。随后 `git ls-remote --exit-code origin refs/heads/main` 返回 `bc8399969698c7d2609e6b580fc3e9a6933b19a0`，与本地已验证里程碑一致。课程仓库提交仍为独立的 `ba08465`。
- 本记录的文档补充也随本地后续提交快进到远端 `main`。该次核对的最终 SHA 和私有性证据见本地 `github-final.json`。

T029 和 T030 已完成技术验证，等待用户确认 Phase 8 收尾。

## 后续维护

后续获授权时，从 `openspec/specs/` 的当前基线出发，按项目内 OpenSpec 的提案、实现、测试和原生归档流程更新。全部进阶需求保存在冻结的 [Spec Kit 范围](../specs/001-recording-mvp/spec.md#functional-requirements)，进入相应阶段时转换为增量规范。Phase 8 只交接基础版。
