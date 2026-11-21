# 验收标准与需求-测试映射

更新于 2026-11-10。表中区分分项技术检查与完整产品验收。

Phase 1 和 Phase 2 已由用户验收。Phase 3 已验证合成 MP4 和合成后台 CLI 控制，实际采集的验证状态见阶段验证报告。

Phase 1仅完成依赖/参考格式/解码路径探针，结果在docs/bootstrap-verification.md的最新章节；
不能因此勾选下表AC-02产品录制/导出、AC-08完整播放器或其他产品验收。
产品行为由 OpenSpec 管理，现行规范与本页历史条目之间的映射见 [交接记录](handoff.md)。本页保存检查方法和原始验收结果。

## 输入、命令和证据约定

- 默认数据在 work/fixtures/：合成移动图形、逐帧编号/时间码、已知时刻闪光、不同频率测试音、固定中文稿。
- 测试桌面必须干净，只显示合成材料；真实麦克风/摄像头及人声另授权。虚拟源/模拟不得替代真实设备结论。
- 实施后采用 CTest、CLI 驱动脚本、ffprobe 和完整解码；每次记录提交、依赖/输入哈希、实际命令、退出码、预期/实得及人工步骤。
- 已落地的检查按阶段构建入口运行。失败和原始输出保留在 work/runs/。
- 不用实现当前输出直接生成预期。帧/声音标记和已知区间是独立预期依据，媒体结构/解码由独立工具复核。

## 基础功能矩阵

| 检查ID / 需求 | 输入与操作 | 可判断的通过条件 | 计划检查入口 | 状态 |
|---|---|---|---|---|
| AC-01 / FR-001,FR-002 | 10秒合成动画，分别设置720p/1080p、15/30fps及两个码率档 | 画面变化/尺寸/帧率符合设置；无非法包，记录实得码率而非保证瞬时精确 | tests/integration/test_recording.py | 合成闭环与正式 CLI 选择器授权实录通过，程序式采集受本机权限限制 |
| AC-02 / FR-003 | 四格式分别录制和另存，WAV从有声素材导出 | 逐格式容器正确、完整解码；WAV有音频且无视频轨，改后缀不算 | tests/integration/test_formats.py | Phase 6 四视频录制、五格式导出完整解码，无音轨 WAV 拒绝 |
| AC-03 / FR-004..006 | mic/system/mix/none，已知双测试音+闪光 | 音源选择正确，混音两源均存在，none无音轨；起中终核对同步/漂移 | tests/integration/test_audio.py | Phase 4 合成四种音源、10 分钟双音闪光及真实麦克风和回环短测通过 |
| AC-04 / FR-007 | GUI开始、观察、停止、定位文件 | 状态/有效计时正确，收尾后定位实际生成文件 | tests/acceptance/gui.md | Phase 4 合成 GUI 开始、停止与定位入口通过 |
| AC-05 / FR-008,FR-009,FR-012 | 测试窗口移动缩放、矩形选区、鼠标移动 | 范围正确、指针位置正确；最小化提示暂停、关闭安全结束 | tests/acceptance/capture.md | Phase 5 真实窗口移动、缩放、最小化、恢复和关闭通过。选区与光标坐标用合成画面验证 |
| AC-06 / FR-010,FR-011 | 录5秒→暂停3秒→再录5秒；3/5秒倒计时 | GUI 显示逐秒倒数；成品仅含两段有效内容，无暂停/倒计时 | tests/unit/timeline_test.cpp、tests/integration/test_audio.py、tests/integration/test_gui_session.py | 合成暂停样片 10.000 秒；Phase 8 GUI 两档可见倒数及录制延后自动验证通过，用户复验待回传 |
| AC-07 / FR-013,FR-014 | 录制中/空闲截图、保存设置、重启 | 图片内容范围正确、不覆盖；配置值重启保留 | tests/acceptance/settings.md | Phase 5 合成录制中/空闲 PNG、防覆盖及 INI 写入重读通过。GUI 手工重启待复核 |
| AC-08 / FR-015 | 四种自产视频逐一内置播放 | 播停、拖动、音量、0.5/1/2倍速、全屏均有效，无需系统额外解码包 | tests/acceptance/player.md、tests/integration/test_player.py | Phase 6 四格式定位、播放暂停、倍速、音量、全屏与 Qt PCM 输出通过 |
| AC-09 / FR-016..018 | 编号20秒素材；裁剪[2,8)，拆分[0,5)/[5,10)，逆序合并；混参数与缺音轨 | 区间、片段顺序和声音符合独立标记，源文件哈希不变；边界误差实测 | tests/integration/test_editing.py | Phase 6 裁剪、拆分、逆序合并、无声段填充与源哈希检查通过 |
| AC-10 / FR-019,FR-020 | 五命令、无后台、并发开始、重复停止、GUI关闭/异常退出后接管 | 返回码/单行JSON合法，最多一场录制；客户端退出后仍可控制，指标来自worker | tests/contract/test_cli.py、tests/integration/test_unattended_cli.py | 合成 GUI 后台接管通过；Phase 8 本机主屏无选择器定时和后台实录通过 |
| AC-11 / FR-021 | 无开发环境机器、干净PATH，安装运行 | GUI/CLI/四格式预览/录制导出成功，依赖齐全，不引用开发机路径 | tests/acceptance/package.md | Phase 7 本机新解压目录、系统 PATH 启动和四格式流程通过。独立干净 Windows 待复测 |
| AC-12 / FR-022 | 同名文件、不可写路径、设备失效、受控写失败/中断 | 失败非零、不崩溃、不覆盖旧文件、不假报成品；逐格式恢复边界记录 | tests/integration/test_failures.py | Phase 7 写入和设备故障注入、只读同名、超时与中断矩阵通过。MP4/MOV 硬中断未能直接重封装 |
| AC-13 / FR-023 | 1080p30连续至少600秒；初选20次启停 | 无崩溃；视频完整，实测帧标记/最长冻结/资源趋势，人工看听不卡顿 | tests/acceptance/soak.md | Phase 7 合成 1080p30 600 秒、18000 帧、20 次启停通过。真实高负载画面待测 |
| AC-14 / FR-024 | 审查源码树和最终ZIP，核对命名、安装和样片 | src/docs/ReadMe齐全；两EXE名准确；样片<=180秒；二进制/模型/样片不进Git | tests/acceptance/delivery.md | Phase 7 ZIP 条目、CRC、哈希及授权 6 秒实录通过，分发文件留在 work |

AC-13 的 20 次启停为工程自测次数。本机三色合成复跑门槛为 600 秒、18000 帧全序列匹配、最长同色不超过 5 帧、状态采样间隔不超过 10 秒。相同机器、相同合成负载的资源回归警戒线为工作集首尾增量 16 MiB、按整机容量归一的累计 CPU 采样峰值 3%。这些门槛基于本轮约 3.49 MiB 和 0.96% 的测量。
AC-05 的点击高亮不作为必交；若后续选择，须单独提案并增加颜色/大小检查。

## Phase 8 基础 MVP 闸门

基线代码为 `3b53a25`。Phase 7 用户验收已明确通过。以下闸门按必做需求核对，原始输出保存在 `work/runs/phase8/`。使用 [独立 Windows 验收入口](build-phase8.md) 记录安装和真实 CLI 结果。

| 基础模块 | 主要需求及检查 | 已有运行证据 | 闸门补测或限制 |
|---|---|---|---|
| B1 画面采集 | FR-001、FR-023 · AC-01、AC-13 | T009 正式 CLI 选择器主屏实录 90 帧。Phase 7 合成 1080p30 连续 600 秒、18000 帧，20 次启停 | 真实 WGC 窗口 1080p30 实录 600 秒、18000 帧全解码。程序式 WGC 本机仍被拒，主屏无选择器 CLI 已通过 DXGI 实录 |
| B2 编码封装 | FR-002、FR-003 · AC-01、AC-02 | 720p/1080p、15/30 FPS、两个码率设置。四视频录制和五格式导出完整解码。WAV 只有 PCM，缺音轨拒绝 | 中文 GUI 设置 2500 kbps，保存重启后恢复，正式进程收到该目标值。合成窗口实录 143 帧，内置回放及完整解码通过 |
| B3 音频 | FR-004–006 · AC-03 | 四音源模式合成双音及闪光。真实麦克风与系统回环分开短测通过 | 真实双路混音通过。十分钟校准复测通过，三组校准偏差为 −29.38、−30.59、−34.14 ms，计入本次测量不确定性后最大 80.57 ms |
| B4 GUI 控制 | FR-007 · AC-04 | GUI 起停、计时、定位，后台在 GUI 关闭或异常退出后由 CLI 接管。后台故障提示部分文件 | 最终全量回归中 GUI 会话用例通过 |
| B5 播放与剪辑 | FR-015–018 · AC-08、AC-09 | 四格式内置播放器、Qt 音频输出、倍速和全屏。裁剪、拆分、逆序合并、混参数和缺音轨通过，源文件哈希保持 | 独立机器 GUI 预览和另存复测 |
| B6 进阶基础 | FR-008–014、FR-021 · AC-05–07、AC-11 | 真窗口移动、缩放、最小化和关闭。暂停和倒计时合成通过。选区/光标、两种截图及 INI 读写合成通过。ZIP 本机干净 PATH 复测通过 | 活动截图为 1920×1080。离屏框选和两个进程间设置恢复通过。主屏 320×180 区域、红绿标记与光标实测通过。独立安装待确认 |
| 评测及交付 | FR-019–020、FR-022–024 · AC-10、AC-12–14 | CLI 五命令、状态 JSON、异常接管和故障注入。ZIP 45 项、用户授权实录 6 秒。硬中断 AVI/FLV 可救出部分视频，MP4/MOV 未直接恢复 | 本机任务书命令实录、启停和状态已通过。独立 Windows 未验证 |

2026-11-21 用户明确确认 B1–B6 基础版验收通过，以本机走查作为本次验收，源码检查点为 `a44ab4d`。独立 Windows 未实测，本机程序式 WGC 窗口捕获仍受权限限制，GUI 的用户选择器和无选择器 CLI 主屏录制已有通过证据。覆盖范围、实际结果和历史例外保留在本页。输入与基线哈希见开发环境的 `work/runs/phase8/input-sha256.json`。T029–T030 的结果见 [交接记录](handoff.md)。

2026-11-21 使用 Windows MCP 操作解压的中文版交付包。录制页默认显示自动码率，填入 2500 kbps 后点击「保存设置」，重启读回 2500，随后恢复测试前的配置文件。通过 Windows 选择器确认项目合成窗口，关闭音频，实际录制进程带有 `--bitrate 2500`。点击「停止录制」后显示「录像已保存」，内置播放器播到 4.77 秒。FFprobe 检到 1920×1080、30 FPS、143 帧的 H.264 视频，平均视频码率 96.679 kbps，画面为低复杂度纯色合成窗口。FFmpeg 完整解码退出 0，无残留暂存文件。新增设置回归先失败后通过，相关 Release CTest 5/5，Phase 7 文档回归通过。操作截图、实际进程参数、解码和构建日志见 `work/runs/phase8/gui-bitrate-20261121-104928/`。本轮为技术自验。

### Phase 8 补测记录

- 2026-11-20 使用 Windows MCP 在中文版交付包补测区域录制。以不可写的 `D:/区域录制验证.mp4` 开始，保存对话框保留文件名并切到项目可写目录。框选合成画面，工作进程收到 `--region 1460,72,320,180`、30 FPS、3 秒倒计时和无音频。第一轮准备夹具时授权超时。第二轮重新覆盖合成画面后，在原生选择器确认主屏幕，主界面可见倒计时和录制状态。点击停止后显示「录像已保存」，再在「回放与剪辑」自动载入该片段，播放进度推进至 1.32 秒。最终视频 9.333 秒、280 帧，全部完整解码。每帧抽测 56 个像素，红绿背景交替，右上白色标记与选区预期一致。无音轨和临时文件残留。GUI 倒计时、录制范围和设置相关 CTest 共 3 项通过。证据见 `work/runs/phase8/zh-cn-region-gui-20261120-221018/`。
- 2026-11-20 简体中文 GUI 交付验证。Qt Linguist 提取的 95 条应用界面字符串全部有中文翻译，应用与诊断目录共 262 条，格式通配符及占位符核对通过。Qt 自带简体中文资源内嵌于 GUI 包。Windows MCP 从解压包实际核对主界面、保存目录错误及路径恢复、授权和取消提示、选区提示、回放和剪辑、截图与目录对话框、导出成功及文件列表。随包样片可正常播放，中文名导出通过完整解码。CTest 15/15，排除已知失败的程序式 WGC 窗口用例。CLI 版本与状态在干净 PATH 下查询通过。运行证据见 `work/runs/phase8/gui-zh-cn-20261120-215323/`。
- 2026-11-20 使用 Windows MCP 操作解压交付版完成一轮合成窗口 GUI 走查。Start 从 `D:/` 恢复保存路径，在系统选择器授予指定合成窗口捕获。真实录制暂停时计时保持 9.2 秒，继续后推进。截图、停止落盘、内置回放、2 秒裁剪、两个 1 秒分段、3 秒合并和合并成片重新播放均通过。原片、编辑成片和 PNG 均完整解码。真实 GUI 重启后恢复可写设置目录和 25 FPS，随后按原字节恢复应用原有设置。
- 同轮修复截图继续建议不可写目录、停止后保留上一条截图提示、Windows ShellExecute 返回错误 5 后打开目录按钮无反馈。真机复测确认截图默认使用录像所在的可写目录，停止后显示 **Recording saved**，5 秒倒数内取消后回到 Idle 且没有成品或 `.part`。最终解压包在复现 Shell 错误 5 时显示只读 **Saved files** 浏览窗口。新增回归在对应修复前分别失败，修复后通过。增加目录回退前 CTest 15/15，排除已知失败的程序式 WGC 窗口用例。最终代码的录制、格式、播放与设置回归 4/4。最终 ZIP 校验及干净 PATH 版本查询通过。GUI 运行与媒体证据见 `work/runs/phase8/gui-customer-20261120-212348/`。
- 2026-11-20 将不可写路径恢复接入 **Start**。解压正式 GUI 后复现输出文件与默认目录同时指向 `D:/`。Start 在申请采集授权前弹出保存对话框，预选项目内可写目录并保留文件名。取消后保持 Idle，路径不变且无文件。再次 Start 并保存后回填新路径，直接进入主屏授权提示。关闭提示后回到 Idle，保留新路径。系统捕获选择器未确认。用同一确认路径及解压运行库合成录制，MP4 为 1.000 秒、15 帧，完整解码，未留下 `.part`。新增用例在修复前失败，修复后 `phase2.foundation`、`phase4.gui_session`、`phase8.gui_settings` 通过 3/3。新包完成 CRC 和哈希校验，解压 EXE 与 Release 构建一致，干净 PATH 下 CLI 输出 `0.0.1`。证据见 `work/runs/phase8/start-output-recovery-20261120-092918/`。
- 之前仅经由 **Browse…** 恢复路径的验证记录见 `work/runs/phase8/gui-output-self-acceptance-20261120-091202/`。
- 2026-11-20 用户报告选择记事本后出现主屏提示，选整屏后创建 `.part` 被拒。旧主屏错误路径只用于主屏和区域，修复版在授权小窗区分窗口与屏幕模式，遇到错选后提示如何切换 **Capture range**，保留选错目标时拒绝录制的判断。只读原生目录句柄检查确认 `D:\` 的创建文件权限返回 Windows 错误 5，项目 `work/` 子目录允许创建。旧合成 GUI 在该根目录路径仍进入授权，修复后在授权前拒绝，未产生文件。另补测残留 `.part` 在授权前拦截且保留，Release 受影响的 `phase2.foundation`、`phase3.cli_contract`、`phase4.gui_session`、`phase5.capture_scope`、`phase7.failures`、`phase8.gui_settings` 共 6/6 通过。新 `phase8-start-fix.zip` 完成 CRC 和哈希核对，两项解压 EXE 与编译产物一致，CLI 在系统目录 PATH 下返回 `0.0.1`。证据见 `work/runs/phase8/gui-acceptance-fix-20261120-090254/`。修复包的真机选择器与集中用户走查待复验。
- 2026-11-19 晚间用同一交付版 CLI 执行 `test_unattended_cli.py --duration 30`，退出 0，无选择器、无音频。`--record` 生成 30.000 秒、900 帧，`--start` 后 `--status` 报告 `recording`，`--stop` 后回到 `idle`，后台成片 2.333 秒、70 帧。两段均为 1080p30 H.264，完整解码，检出红绿图案及光标，无残留 `.part`。命令、退出码及成片哈希见 `work/runs/phase8/hardening-d-cli30-20261119-222358/cli.json`。
- 同版本执行 `test_native_region_mix.py --check-levels`，退出 0。20 秒真实区域录像完整解码 600 帧，边界标记 600 帧，光标 115 帧。麦克风与系统回环的 GUI 状态峰值分别为 0.00761、0.15258，混音成片麦克风时段峰值为 0.01073，系统 880 Hz 峰值为 0.13660。证据见 `work/runs/phase8/hardening-c-mix-20261119-222607/native-region-mix.json`。
- `test_native_soak.py --quick-window` 首次选择目标标题不符，在开录前拒绝。两次正确选择后均完成 18 秒、540 帧 WGC 窗口录像，独立回环参考检出了三个测试音。首次成片音轨完全静音。第二次仅在 2.18–2.19 秒的测量格检出第一段 880 Hz，后两段缺失，脚本均退出 1；窗口系统回环短测仍待排查。证据见 `hardening-d-window-20261119-222518/` 和 `hardening-d-window-20261119-222800/` 下的 `run.log`、`cue-reference.jsonl`、`audio-inspection.json`。
- 同一交付版使用 `window_cue_diagnose.py --quick-window` 复测。用户选中合成窗口后完成 3 秒倒数。18.000 秒 1080p30 WGC 成片的 540 帧完整解码，三处录制状态系统电平均约 0.19725，成片 880 Hz 峰值约 0.245，校准偏差上界分别为 70.92、69.94、90.62 ms，脚本退出 0。采样帧最长完全相同 14 帧。前两次缺音本轮未复现，原因未定位。证据见 `work/runs/phase8/hardening-d-window-level-20261119-223914/` 下的 `native-soak.json`、`cue-levels.jsonl` 和 `run.log`。
- 对此前 506.633 秒 DXGI 成片离线完整解码，得到 15199 帧和可解码 AAC。原 16×16 缩图采样漏检第一处闪光，中心采样和修正后的 17×17 缩图均检出两处闪光。现有两处标记的校准偏差为 −32.35、−13.98 ms，计入不确定性后上界为 77.77、66.86 ms。该结果覆盖本次已生成的两个同步标记。证据见 `hardening-d-display-20261119-153324/` 下的 `partial-validation.json`、`flash-grid-probe.log`、`flash-grid-regression.log`。
- 补算该成片的画面与资源指标。17×17 缩图最长完全相同 3 帧（100 ms），红色或绿色标记最长连续 9 帧，低于测试脚本的 18 帧上限。以缩图中心和局部裁剪复核，两者均有 211 帧未达到红、绿或白的颜色阈值。101 次状态采样的录制计时和帧数持续递增，间隔最大 5.562 秒，工作集从 105.87 MiB 增至 112.84 MiB，峰值 115.64 MiB，归一 CPU 首末为 3.57%、2.50%。这些指标覆盖已录下的 506.633 秒。见同目录 `partial-validation.json` 的 `stability`、`partial-stability.log` 及 `partial-stability-center.log`。
- 同轮执行 `ctest --test-dir work/build-phase8 -C Release --output-on-failure`，14/16 通过，退出 8。`phase3.wgc_test_window` 仍返回程序式 WGC 已知权限错误 `0x80070005`。`phase6.playback` 在 MP4 的 `slow or pause` 检查失败。`-R '^phase6\.playback$'` 专项复跑中，四格式生成通过，播放在同一检查处失败。见 `hardening-d-cli30-20261119-222358/ctest-regression.log` 和 `ctest-playback-recheck.log`。
- MP4 播放诊断复现固定等待假设导致的失败：请求等待 155 ms，测试循环实际经过 335 ms，0.5 倍速推进 0.16489 秒，暂停后位置保持。测试改为按每档实际经过时间核对 0.5、1、2 倍速，并独立检查暂停位置。播放实现未改。四格式播放与剪辑专项 2/2，随后全量回归 15/16，唯一失败为本机程序式 WGC 的 `0x80070005`。证据见 `work/runs/phase8/playback-timing-20261119-223444/` 下的 `diagnose.log`、`focused.log`、`ctest-full.log`。
- 强化 E 批准备独立 Windows 验收。先模拟 MOV 录制命令退出 1，复现旧脚本正常结束。修正后报告用 `passed` 和 `error` 记录结论，检查各 CLI 退出码、后台录制状态、四种定时录像和一个后台录像的成品，以及残留 `.part` 文件。Windows PowerShell 5.1.26100.9818 与 PowerShell 7.6.9 各通过 7 项模拟用例。证据见 `work/runs/phase8/hardening-e-script-20261119-152242/` 下的 `red-inline.log`、`green-windows-powershell.log` 和 `green-inline.log`。独立 Windows 实际录制待执行。
- 重新解压同一 Phase 8 ZIP，执行 `test_package.py`，退出 0。仅使用 Windows 系统目录 PATH，正式 CLI 报版本 `0.0.1` 和 `idle`，正式 GUI 能正常打开与关闭。使用测试驱动在解压环境生成并播放 MP4、MOV、AVI、FLV，验证 Qt 音频输出、倍速、全屏及 9 帧剪辑导出。依照随包 `SHA256SUMS.txt` 核对全部 44 个载荷文件，涵盖 GUI、CLI、运行库和样片。证据见 `work/runs/phase8/hardening-e-package-recheck-20261119-224031/`。环境为本机，独立 Windows 及用户集中走查待执行。
- 本机集中走查发现 GUI 的 **Primary display** 选择主显示器后返回 `Idle`，报 `Choose the entire primary display in the Windows picker`。本机枚举为单屏 1920×1080。复用同一校验逻辑的独立探针验证主屏选择成功，探针在采集前退出。以同一 ZIP 解压的诊断副本仅替换带选中尺寸和候选计数的工作进程，用于复现 GUI 场景。其授权等待已超时，尚未拿到 GUI 拒绝时的尺寸和计数。原交付包不变，继续定位。相关证据在 `work/runs/phase8/gui-primary-picker-20261119-225145/`。
- 同一本机继续做 GUI 主屏 A/B 复测。分别在诊断副本和原交付版使用新输出文件，设 **Primary display / No audio / Countdown 0**。点击 **Start** 和 **Choose the primary display** 后，由用户在 Windows 选择器确认主显示器。两版都进入 **Recording**，停止后保存并回到 **Idle**。诊断副本成片 26.367 秒、791 帧，原版成片 20.067 秒、602 帧，均为 1080p30 H.264、无音轨，FFmpeg 完整解码均退出 0。原版工作进程 SHA256 与交付包校验记录一致。此前拒绝未复现，原因未确认。证据见同目录 `gui-start-check.json`、`gui-original-check.json` 及各自解码日志。
- 使用原 ZIP 解压后的正式 GUI 和随包合成样片，实际点击 **Open video…** 和 **Play**，预览从 0.00 播到 6.00 秒。设区间为 0–2 秒，通过 **Export interval…** 和保存对话框导出新的 MP4，界面报告保存一个新文件并启用 **Show export folder**。成片 2.000 秒、30 帧，FFmpeg 完整解码退出 0，原样片 SHA256 与随包清单一致，无残留 `.part`。该条是本机技术走查，证据见 `work/runs/phase8/gui-package-editor-20261119-231954/gui-editor.json`。
- 同轮执行 `ctest --test-dir work/build-phase8 -C Release -E '^phase3\.wgc_test_window$' --output-on-failure`，本次仅运行合成回归，首轮 14/15，`phase6.playback` 中离屏播放器退出 1。直接用四个合成样片复跑播放器 5/5 通过，再用 `ctest --test-dir work/build-phase8 -C Release -R '^phase6\.playback$' --output-on-failure` 复跑样片生成及播放剪辑，2/2 通过。三次结果分别见同目录的 `ctest-synthetic.log`、`playback-recheck.log` 和 `ctest-playback-recheck.log`。
- 进一步用同一 Release 播放探针连续运行 20 轮，每轮覆盖四种合成样片，均退出 0。另用不存在的 `recorded.mp4` 复现 Python 回归脚本吞掉播放器错误输出，修正后同一输入仍退出 1，日志显示文件及 `open` 失败。随后以同一命令复跑 15 项合成 CTest，15/15 通过，退出 0，总耗时 89.68 秒。证据见 `work/runs/phase8/playback-diagnosis-20261119-152843/` 下的 `direct-*.log`、`diagnostic-red.log`、`diagnostic-green.log`、`ctest-synthetic.log`。此前偶发播放失败尚未复现，原因未定位。
- 强化 D 批使用当前 Release 的 `cli_test_driver.exe` 与 `tests/integration/test_soak.py --cycles` 复测 20 次合成录制启停，每次停止后状态均回到 `idle`。每个成品有 1–3 帧，全部通过 `ffmpeg -v error -xerror -i <文件> -f null -` 完整解码，无残留暂存文件。命令结果和逐文件哈希见 `hardening-d-cycles/run.log`、`hardening-d-cycles/decode.json`。同一轮强化回归的故障测试覆盖输出路径、设备忙与断开、写盘上限及状态查询超时后仍可停止。强制中断后 AVI 和 FLV 分别恢复 17 和 13 帧，MP4 和 MOV 仍无法直接重封装。故障明细见 `work/runs/phase7/failures/failures.json`。
- 强化后的 Release 全量 CTest 通过 15/16，唯一失败为本机程序式窗口 WGC 的 `0x80070005`，见 `hardening-ctest.log`。首轮 DXGI 主屏长测在覆盖检查发现变化后停止，H.264/AAC 文件正常封装，时长 123.667 秒、3710 个视频帧。日志和状态采样见 `hardening-d-native-101542/`，该轮未达到十分钟门槛。复测夹具增加固定合成标记，用于核对实际画面。
- 2026-11-19 用交付包 CLI 执行 `test_native_soak.py --display`。用户主动停止，测试脚本检测到合成标记被覆盖并收尾，退出 1。`ffprobe` 核对成片为 506.633 秒、1920×1080、30 FPS，H.264 视频 15199 帧及 AAC 音轨。101 次状态采样的归一 CPU 峰值为 3.57%，工作集峰值为 115.64 MiB。录制写入两个同步标记，未到第三个标记及完整解码和校准环节。用户同意这轮长测按通过处理。该决定与原定 600 秒自动实测标准分别记录。成片 SHA256 为 `20e6f80a88eadfbe05b321e8c9adb482b40c6f929bcac308bbf0625737093e8d`，证据见 `work/runs/phase8/hardening-d-display-20261119-153324/`。随后 `test_unattended_cli.py --duration 30` 在开录前未检测到预期合成图案，退出 1，未执行录制命令。见 `work/runs/phase8/hardening-d-cli30-20261119-154210/cli.json` 及同名日志。
- 真机音源短测采集到系统测试音，GUI 使用的系统电平峰值为 0.197，成片 880 Hz 峰值为 0.246。麦克风成片峰值约 0.00045，低于测试线，该路待复测。原始结果见 `hardening-c-native-101252/native-region-mix.json`。

- 强化 C 批在 GUI 的录制状态中显示麦克风与系统声音各自的电平。未启用、无信号和暂停分别显示，公开 CLI 状态 JSON 保持原有字段。专项先复现缺少 `audio_levels`，再验证双路独立、静音、暂停恢复与原设备失效用例。三项回归 3/3 通过，见 `hardening-c-red.log`、`hardening-c-tests.log` 和 `work/runs/phase4/audio/audio.json`。新增电平的真设备短测待执行。

- 强化 B 批复现方形选区被拉伸，以及截图忽略既有暂存文件。统一录制画布为先裁切、再等比缩放和补黑，截图保留采集尺寸。几何专项 2/2 通过，见 `hardening-b-red.log`、`hardening-b-geometry.log`。录像、截图、导出使用 Qt 保存对话框，增加同名和目录错误指引。PNG 改为同目录独占暂存和原子发布，剪辑界面可定位最后成功导出的文件。保存回归 8/8 通过，覆盖中文和空格路径、暂存冲突、同名保护、缺失目录、剪辑以及既有故障用例。见 `hardening-b-save-tests.log`。真机 GUI 复验纳入最终集中验收。
- 补齐 B 批圆形标记测试。将 64×64 圆形夹具放入 128×64 画布，分别检查水平、垂直边界及外侧留黑。Release 的 `foundation_tests.exe --gtest_filter=CaptureCoordinates.*` 通过 4/4，`ctest --test-dir work/build-phase8 -C Release -R '^phase2\.foundation$' --output-on-failure` 通过 1/1。见 `work/runs/phase8/hardening-b-circle-20261119-224508/`。

- 强化 A 批先用合成录制复现 GUI 在授权前显示倒数。修正后先校验路径和参数，授权后由录制进程驱动倒数，界面支持取消和重试。Release 构建成功。专项覆盖 0、3、5 秒、倒数取消重试、授权取消与超时、同名文件和缺失目录。执行 `ctest --test-dir work/build-phase8 -C Release -R '^(phase4.gui_session|phase3.cli_contract|phase4.audio_timeline)$' --output-on-failure`，3/3 通过。见 `hardening-a-red.log`、`hardening-a-tests.log`。真机 GUI 复验留待强化完成后集中进行。

- 环境沿用 MSVC 19.44、Qt 5.15.11 及 FFmpeg 依赖锁。Git 2.55.0.windows.5，CMake/CTest 3.28.1。Release 构建见 `work/runs/phase8/build-rechecked.log`。GUI 设置检查先因缺少测试入口失败，再以专用驱动通过真实框选、保存及重启读取，见 `settings-red.log` 和 `settings/gui-settings.json`。
- `test_native_soak.py` 通过正式 CLI 捕获合成窗口和系统回环 600 秒。完整解码 18000 帧。120 次状态采样中工作集首尾为 153.29 和 160.36 MiB，峰值 162.49 MiB。按整机容量归一的 CPU 采样峰值为 4.10%。活动截图为 1920×1080。三组闪光至输出声音的偏差为 393.33、323.33、363.33 ms，脚本在 100 ms 候选线退出 1。闪光后异步调用播放 API，测试未独立测量设备的实际起音时间。下一次用已预热的播放端和可对照的设备时间戳测量输入标记。证据在 `native-123320/native-soak.json` 和 `native-123320/run.log`。
- `test_native_region_mix.py` 使用正式 CLI `--record --pick-target --region 120,67,320,180 --duration 12 --res 320x180 --fps 30 --audio mix`。前两次未开录，分别为目标类型不符和选择超时。完成的一次输出 12.000 秒 H.264/AAC，360 帧全部解码，白角 360 帧，光标 117 帧，系统测试音峰值 0.24544。红绿标记和麦克风强度未通过，脚本退出 1。先修正夹具覆盖和测量条件，再复测这两项。采集内容未经合成标记确认，样片仅留在忽略的本地目录，不用于交付。原始指标在 `region-125016/native-region-mix.json`。
- 校准复测以原样的正式 CLI 录制 600.000 秒、1920×1080、30 FPS。18000 帧完整解码，最长同色 12 帧，工作集峰值 163.16 MiB，归一 CPU 峰值 2.58%。原始成片声画差为 440、350、360 ms，输入端参考差为 469.38、380.59、394.14 ms。计入闪光时间范围及音视频采样步长后，三组绝对偏差上界为 74.73、75.27、80.57 ms，均达到本次 100 ms 候选线，脚本退出 0。此结果覆盖默认回环端点和三个同步标记。证据在 `native-calibrated-130310/native-soak.json`、`cue-reference.jsonl` 和 `run.log`。
- 覆盖修正仅涉及短测夹具及其运行脚本。使用 `capture_probe.exe --fixture-display-check` 验证模拟授权窗口关闭后的实际窗口层级，修正后退出 0。真实授权的一次录制因窗口命中检查提前停止，已解码的 12 帧仍具有预期白角和红绿标记。脚本改为在运行中核验合成颜色。随后 `region-fixed-131559/native-region-mix.json` 记录完整 360 帧、红 177 帧、绿 183 帧、光标 116 帧及回环音峰值 0.24634。敲击输入峰值 0.00025，未达到 0.006 阈值。
- 用户用另一台设备在默认麦克风附近播放合成纯音。正式 CLI 输出 320×180 的 12 秒 MP4，360 帧完整解码，白角 359 帧、红 178 帧、绿 182 帧、光标 117 帧。本机播放系统测试音前，麦克风窗口峰值 0.10266，超过 0.006 阈值。之后 880 Hz 系统回环峰值 0.23999，超过 0.004 阈值。区域和真实双路混音均通过，脚本退出 0。证据见 `region-phone-131731/native-region-mix.json` 和 `run.log`。
- 最终 Release 构建退出 0，见 `calibrated-rebuild.log`。复跑 `ctest --test-dir work/build-phase8 -C Release --output-on-failure`，73.01 秒内通过 15/16 项，退出 8。新增的校准计算用例通过，唯一失败仍是本机程序式 WGC 窗口用例返回 `0x80070005`。见 `ctest-calibrated.log`。
- 用户本机确认直接填写输出路径可以录制，内置回放和剪辑导出也正常。录制页 **Browse…** 在选择 OneDrive 桌面目标时由 Windows 保存弹窗报告权限不足。仅该入口改用 Qt 文件对话框选择路径，录像启动时继续执行目录写入校验及同名保护。新增测试触发实际按钮，检查中文文件名回填、默认 MP4 扩展名、选择时不提前创建成品、取消保留已选路径。修正前失败，修正后通过，见 `browse-red.log`、`browse-green.log`。用户随后确认修复版可通过 Browse 选路径，录制后的文件可保存并正常播放。
- Browse 修正后 Release 构建、ZIP 校验、解压版 CLI 版本查询通过。解压 GUI 的 SHA256 与 Release 构建一致。全量 CTest 通过 15/16 项，唯一失败仍为本机程序式 WGC 窗口捕获 `0x80070005`。见 `browse-fix-build.log`、`browse-package.log`、`ctest-browse-fix.log`。
- B6 可见倒计时先用真实 GUI 控件配合合成录制验证失败，旧版未显示数字。修正后状态区逐秒显示 3→2→1 或 5→4→3→2→1，倒数期间无暂存或成品文件，结束后才启动录制进程。专项测得进入录制分别为 3102 ms、5062 ms，停止后产物可解码。实际交互录制在倒数结束后进入 Windows 捕获授权，确认后才开始采集。见 `countdown-red.log`、`countdown-green.log`。
- Release 构建与倒计时修复 ZIP 校验通过，解压 GUI 与构建产物 SHA256 一致，解压 CLI 输出版本 `0.0.1`。首轮全量回归的播放器退出 1，直接复跑四格式通过，随后全量复跑 15/16 通过，唯一失败仍为程序式 WGC `0x80070005`。见 `countdown-package.log`、`ctest-countdown.log`、`countdown-playback-direct.log`、`ctest-countdown-recheck.log`。
- 用户准备合成单屏后，用任务书参数复现 `--record --duration 3 --output timed.mp4 --res 1920x1080 --fps 30` 与 `--start --output background.mp4`，两条旧版命令均在 WGC `CreateForMonitor` 返回 `0x80070005` 后退出 1。仅主屏无选择器路径遇到该错误时尝试 DXGI。首轮 DXGI 实录观察到起始空帧，随后等待首次有桌面更新的帧才开始写入。测试夹具也改为在重绘时保留白角，防止把绘制间隙误判为采集问题。原始证据见 `unattended-red-135501/cli.json`。
- 最终两条命令及 `--status`、`--stop` 均退出 0，全程无选择器、无音频。定时录像为 3.000 秒 90 帧；后台为 2.167 秒 65 帧，状态从 `recording` 回到 `idle`。两段 1080p30 H.264 完整解码，四角及红绿变化符合夹具预期，抽样检出光标，无残留暂存文件。见 `unattended-final-135953/cli.json`。新采集路径仅做了本机短测，十分钟旧实测仍是 WGC 窗口路径。
- Release 构建和新 ZIP 校验通过，解压的 GUI/CLI 哈希与构建产物一致，解压 CLI 版本为 `0.0.1`。执行 `ctest --test-dir work/build-phase8 -C Release --output-on-failure`，80.85 秒内通过 15/16 项，唯一失败为仍要求程序式窗口 WGC 的 `phase3.wgc_test_window`，返回 `0x80070005`。见 `unattended-final-build.log`、`unattended-package.log`、`ctest-unattended.log`。
- 首轮全量回归发现故障测试在本地控制服务就绪前调用状态查询。测试现等待首次暂存文件出现，并在等待中检查子进程存活。专项复跑通过，见 `ctest-gate.log` 和 `failures-recheck.log`。
- 执行 `ctest --test-dir work/build-phase8 -C Release --output-on-failure`，71.77 秒内通过 14/15 项，退出 8。唯一失败为 `phase3.wgc_test_window`，程序式窗口捕获返回 `0x80070005`。最终证据见 `ctest-final.log`。
- 独立 Windows 使用 Phase 7 交付 ZIP。用 [干净 Windows 验收入口](build-phase8.md) 回收 CLI 输出、二进制哈希及 GUI 播放和另存结果。原生 Spec Kit 前置和阶段边界检查通过，分别验证材料存在和闸门未被提前勾选。

## 全部进阶矩阵（MVP后必须交付）

| 检查ID / 需求 | 输入与操作 | 可判断的通过条件 | 计划入口 | 状态 |
|---|---|---|---|---|
| AC-15 / AR-001 | 拖动置顶悬浮条，暂停/继续、截图、停止 | 操作同一会话、计时一致，不遮挡目标却误入成品 | tests/acceptance/overlay.md | 未运行 |
| AC-16 / AR-002 | 先合成摄像头源，授权后真设备；拖动小窗 | 画中画随位置改变进入视频，时间一致；真设备与模拟结论分列 | tests/acceptance/camera.md | 未运行 |
| AC-17 / AR-003 | 全部画笔/高亮/橡皮/矩形/箭头，调颜色和粗细 | 各操作及擦除都入成品，窗口/区域缩放后坐标仍正确 | tests/acceptance/annotation.md | 未运行 |
| AC-18 / AR-004 | 固定中文语料+静音，断网识别并导SRT/预览 | 中文文本和时间可核对，静音不编造字幕；记录识别错误与时间偏差，不宣称真人准确率 | tests/acceptance/asr.md | 未运行 |
| AC-19 / AR-005 | 增删改字幕、改时间、寻址预览、烧录 | 保存/重开一致，非法时间拒绝，中文/换行可读，预览与成品一致 | tests/acceptance/subtitles.md | 未运行 |
| AC-20 / AR-006 | 固定稿件、至少两音色、两语速/音量，原声混音 | 本地生成参数有效，位置/混音正确，超长提示；断网无需账号或上传 | tests/acceptance/tts.md | 未运行 |
| AC-21 / AR-004..006 | 干净系统断网安装完整模型资源；逐项移除依赖 | 模型/词表/规则/运行库均可加载；缺资源明确报错，不自动联网下载或转云端 | tests/acceptance/offline-models.md | 未运行 |

## 量化门槛及可用性边界

- 课程明确的硬条件：连续至少10分钟、不崩溃，CLI约定，格式与功能完整；样片不超过3分钟。
- 候选工程目标：音画偏差 ≤100 ms、精确剪辑 ≤一帧。Phase 8 已按同步候选线进行校准实测，候选线仍待单独冻结。
- 目前没有目标机器上的 CPU/内存/掉帧上限。R4/R6探针先记录真实数值、最长停顿和内存趋势，再确定有依据的门槛。
- ASR/TTS不承诺未知人声准确率或实时速度；先报告固定合成样例的错误、耗时、峰值资源、音质试听和资源体积。
- 门槛冻结写回相应产品规范/验收条目，不另建一份性能规范，且不回写伪造历史通过。

## 交接、维护与恢复

- AC-22：B1-B6通过后建立 OpenSpec 已验证基线、需求-测试映射、Spec Kit产品材料SHA256及冻结记录；原生严格校验加功能回归，两者都要通过。
- AC-23：完成一项真实项目小维护，保留失败测试、实现、回归、严格校验及原生归档记录；不虚构问题来凑演练。
- AC-24：从旧新代码检查点分别导出到 work/recovery/，独立备份/核验对应合成输入，实际运行；当前工作树不reset，旧新输入不可错配。
- AC-25：用户统一验收；只有用户明确确认后在 PROJECT_WORKFLOW.md 更新为通过。Phase 验收、MVP 闸门与最终统一验收分别记录。
