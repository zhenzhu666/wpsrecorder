# Phase 8 基础版使用与验收

本机和独立 Windows 使用同一个 GUI 走查修复包 `work/delivery/wpsrecorder-basic-0.0.1-win-x64-phase8-gui-verified.zip`。

## 独立 Windows 验收

在没有安装开发工具的独立 Windows 10/11 x64 上，将上面的修复包解压到新的可写目录。进入解压后的根目录，确保 `exe_cli/wpsrecorder_cli.exe` 存在。

1. 准备只显示合成内容的单屏，关闭其他可见内容。从解压目录打开 **Windows PowerShell**，将 [验收命令](../tests/acceptance/clean_windows.ps1) 全部复制并粘贴运行。脚本用置顶红绿测试画面覆盖主屏，调用任务书的主屏 CLI，录制默认无音频。保持测试画面在前台。
2. 等到终端显示 `clean-windows.json` 路径。报告的 `passed` 为 `true` 表示 CLI 命令、录制状态和五个输出文件检查通过。若为 `false`，保留报告中的 `error`、退出码及原始输出。
3. 双击 `exe_cli/wpsrecorder.exe`。点 **Playback and editing**，逐一打开刚生成的 MP4、MOV、AVI、FLV，确认能播放。选一个区间用 **Export interval** 另存，并打开导出文件。若录制被拒，仍可打开 ZIP 自带 `sample/` 的实录或 `work/runs/phase8/clean-playback-inputs.zip` 内四个合成格式样片，单独记录 GUI 安装和预览结果。
4. 回传 `clean-windows.json`，并说明四种格式播放和另存各自是否成功。只有生成的测试媒体需要进一步检查时才提供媒体。

这次记录区分独立机器上的真实程序式 CLI、GUI 启动、内置预览及导出。开发机的干净 PATH 结果单独保存。

修复包共 45 个条目，CRC 与文件哈希已校验，解压后在仅含 Windows 系统目录的进程 PATH 下查询 CLI 版本成功。ZIP 的 SHA256 为 `05732b583724e67a4bacb5e2aa74b975a836a32d574ca30a29b36811b1e44c91`。前一版四格式和剪辑的本机测试记录在 `work/runs/phase8/hardening-e-package-recheck-20261119-224031/package-smoke.json`。独立机器与集中用户验收待执行。

## 任务书的无选择器 CLI

在普通 Windows 登录会话中准备只显示合成内容的主屏。打开新解压目录的 PowerShell，使用尚不存在的文件名。执行下列命令时会直接录制主屏，默认无音频。

```powershell
.\exe_cli\wpsrecorder_cli.exe --record --duration 30 --output timed.mp4 --res 1920x1080 --fps 30
.\exe_cli\wpsrecorder_cli.exe --start --output background.mp4
.\exe_cli\wpsrecorder_cli.exe --status
.\exe_cli\wpsrecorder_cli.exe --stop
.\exe_cli\wpsrecorder_cli.exe --status
```

后台录制中应返回 `recording` 和递增的帧数，停止后应返回 `idle`。两个 MP4 应能打开播放。主屏直录在 WGC 的 `CreateForMonitor` 返回 `0x80070005` 时尝试 DXGI Desktop Duplication，DXGI 拒绝访问时报告错误。窗口、区域和显式选择器走各自原有的路径。 [Microsoft DXGI 桌面复制说明](https://learn.microsoft.com/windows/win32/direct3ddxgi/desktop-dup-api)

## 本机集中走查

将 GUI 走查修复包解压到新目录，打开其中的 `exe_cli/wpsrecorder.exe`。准备一个可写的输出目录，再打开一页只含测试文字的记事本，把主屏上的个人内容收起。全程可用 **No audio**。主屏直录、CLI、双路混音和四格式专项已有结果，本轮只走下面这一条 GUI 流程。

本机 `D:\` 根目录返回 Windows 错误 5。如果选中的目录无法写入，**Start** 会直接打开 **Choose a writable folder for this video**，预选可写目录并保留文件名。点 **Save** 后会继续当前录制流程。点 **Cancel** 则返回 **Idle**。授权小窗中的说明会根据 **Capture range** 提示使用「共享你的窗口」或「共享你的屏幕」。

默认目录不可写时，**Screenshot** 会优先复用可写的录像目录。成功停止后显示 **Recording saved**。Windows 阻止软件打开资源管理器时，**Show output folder** 和 **Show export folder** 会在软件内打开只读文件列表。

1. **5 秒倒数并取消。** 用 **Video output → Browse…** 选择新文件 `cancel-test.mp4`，设 **Capture range → Window** 和 **Countdown (s) → 5**。点 **Start**，先在软件的窗口列表选记事本，再点 **Choose the requested window**，在 Windows 选择器的「共享你的窗口」里选同一个记事本。回到主界面看到数字后，趁倒数未结束点 **Cancel countdown**。应回到 **Idle**，目录里没有 `cancel-test.mp4` 或 `cancel-test.mp4.part`。
2. **3 秒倒数后录一段区域视频。** 换新文件 `region-test.mp4`，设 **Region on primary display** 和 **Countdown (s) → 3**。点 **Start** 后拖出一个包含测试文字的矩形，松开鼠标确认选区。尽量把录屏主界面留在选区外。点 **Choose the primary display**，在 Windows 选择器左上角切到「共享你的屏幕」，选主显示器并确认。观察 `3 → 2 → 1`，之后应进入 **Recording**。录几秒后点 **Pause**，等两三秒核对计时停住，再点 **Resume**。录制中点 **Screenshot** 保存 `region-shot.png`，最后点 **Stop**。应成功落盘，录像和截图都只包含框内画面，文字比例正常。输出比例不同时，成片可能有黑边。
3. **沿着刚录的文件体验剪辑。** 点 **Show output folder** 找到 `region-test.mp4`，在 **Playback and editing** 里播放。设 `Start = 0`、`End = 2`，点 **Export interval…** 另存为 `region-clip.mp4`。用 **Show export folder** 找到并打开剪辑文件，确认它可以播放约两秒，原录像仍在。如果上一步没生成录像，可以用包里的 `sample/wpsrecorder-sample.mp4` 继续体验编辑。
4. **保存设置并重启一次。** 在主界面用 **Default output folder** 旁的 **Browse…** 选择刚用的目录，设置 `1280 × 720`、`25 FPS`、**No audio** 和 `3` 秒倒数。点 **Save settings**，看到 **Settings saved** 后关闭软件，再打开核对这几项。

这一轮只需报有问题的步骤、你点了什么，以及看到的提示。某一步卡住可以先跳过，继续做其他能完成的步骤。同一问题无需反复尝试。如果都顺利，回复「本机整轮通过」即可。独立电脑的检查另见[独立 Windows 验收](#独立-windows-验收)，每台独立验收机器做一次即可。

## 自动与真机复测命令

`tests/integration/test_native_soak.py` 通过已授权的 Windows 选择器录制专用合成窗口和系统回环，持续 600 秒。选择 **wpsrecorder Phase 8 synthetic stability window**，保持该窗口开启，暂停其他音频。脚本记录三个闪光和 880 Hz 测试音，保存活动截图，并将成片声画差减去同一 QPC 时钟下的参考声画差。闪光参考取绘制前和合成刷新后的时间范围，音频参考取独立 WASAPI 回环的起音样本。报告保留原始偏差、校准值和采样不确定性。 [WASAPI 时间戳说明](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudiocaptureclient-getbuffer) [DWM 刷新说明](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/nf-dwmapi-dwmflush)

强化计划的主屏长测在该脚本加 `--display`，从交付包的 CLI 运行，记录 DXGI 后端和采样帧停滞。准备只显示合成内容的单屏，保持测试窗口覆盖主屏并暂停其他音频。交互窗口短测使用 `--quick-window`，确认同名合成窗口后等待 3 秒，检验有声录制。任务书定时与后台短测使用 `test_unattended_cli.py --duration 30`。三项脚本都使用新的本地证据目录。

`tests/integration/test_native_region_mix.py` 在专门清理、用户明确授权的单屏上短测。点击 **Choose the primary display**，从选择器左上角切换到 **共享你的屏幕** 并确认主显示器。红绿画面恢复后，用另一台设备靠近默认麦克风播放约三秒合成纯音。本机第六秒播放系统测试音。夹具在授权窗口关闭后覆盖主屏，并在录制期间抽查采集区域的合成颜色。

复验双路电平加 `--check-levels`，脚本录制 20 秒，并在第 14 秒播放本机测试音。手机纯音在录制前半段播放，记录的 GUI 电平与成片音轨都要分别检出两路信号。

两项脚本参数一致，依次传入 Release `capture_probe.exe`、`wpsrecorder_cli.exe`、项目 FFmpeg 根目录和一个新的本地证据目录。测试探针 `capture_probe.exe --fixture-display-check` 只显示合成窗口，用于验证模拟授权窗关闭后的覆盖顺序。命令本身不启动采集。

离屏 GUI 框选和跨进程设置检查可以独立运行。

```powershell
ctest --test-dir work/build-phase8 -C Release -R '^phase8.gui_settings$' --output-on-failure
```

阶段证据和输入哈希保存在 `work/runs/phase8/`，闸门状态见 [验收矩阵](acceptance.md#phase-8-基础-mvp-闸门)。
