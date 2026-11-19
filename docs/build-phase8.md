# Phase 8 干净 Windows 验收

在没有安装开发工具的独立 Windows 10/11 x64 上，将 Phase 8 的 `wpsrecorder-basic-0.0.1-win-x64-phase8.zip` 解压到新的可写目录。进入解压后的根目录，确保 `exe_cli/wpsrecorder_cli.exe` 存在。

1. 准备只显示合成内容的单屏，关闭其他可见内容。从解压目录打开 **Windows PowerShell**，将 [验收命令](../tests/acceptance/clean_windows.ps1) 全部复制并粘贴运行。脚本用置顶红绿测试画面覆盖主屏，调用任务书的主屏 CLI，录制默认无音频。保持测试画面在前台。
2. 等到终端显示 `clean-windows.json` 路径。报告的 `passed` 为 `true` 表示 CLI 命令、录制状态和五个输出文件检查通过。若为 `false`，保留报告中的 `error`、退出码及原始输出。
3. 双击 `exe_cli/wpsrecorder.exe`。点 **Playback and editing**，逐一打开刚生成的 MP4、MOV、AVI、FLV，确认能播放。选一个区间用 **Export interval** 另存，并打开导出文件。若录制被拒，仍可打开 ZIP 自带 `sample/` 的实录或 `work/runs/phase8/clean-playback-inputs.zip` 内四个合成格式样片，单独记录 GUI 安装和预览结果。
4. 回传 `clean-windows.json`，并说明四种格式播放和另存各自是否成功。只有生成的测试媒体需要进一步检查时才提供媒体。

这次记录区分独立机器上的真实程序式 CLI、GUI 启动、内置预览及导出。开发机的干净 PATH 结果单独保存。

本机解压验证使用系统目录 PATH，GUI 启停、CLI 版本与空闲状态、四格式合成录制与回放、9 帧裁剪导出均通过。结果见 `work/runs/phase8/hardening-package-102130/package-smoke.json`。ZIP 共有 45 个条目，SHA256 为 `3ce026e5de0d831bb959a9c85d99016a6934c059709b719f4c21650b5e438e05`。独立机器与集中用户验收待执行。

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

## 本机补测

集中验收使用 `work/delivery/wpsrecorder-basic-0.0.1-win-x64-phase8.zip`。解压后双击 `exe_cli/wpsrecorder.exe`。

1. 用 **Video output → Browse…** 选择可写目录和新文件名，选 **Window**、**Microphone**，然后点 **Start**。选空白记事本，完成 Windows 授权。分别以 3 秒和 5 秒重试，确认授权后逐秒倒数，取消后可再开始。开始录制后仅使用测试内容，核对麦克风电平和成片声音。
2. 用新的输出文件名测试 **Region on primary display**。在只显示合成内容的主屏框选一块区域，确认主显示器。录制中点 **Pause**，检查计时暂停，再点 **Resume** 和 **Screenshot**。保存 PNG 后点 **Stop**，检查录像和截图内容都在框内，成片没有压扁文字。
3. 使用 **Show output folder** 定位 MP4，进 **Playback and editing** 回放并用 **Export interval…** 另存一段。用 **Show export folder** 找到新文件，确认能播放且原视频仍在。
4. 用 **Save settings** 保存默认目录、分辨率、帧率和音源，关闭再打开，确认设置保留。回传各步骤的通过情况及遇到的报错。

复验可见倒计时使用 `work/delivery/wpsrecorder-basic-0.0.1-win-x64-countdown-fix.zip`。解压后打开 `exe_cli/wpsrecorder.exe`，选择 **Window** 和一个新文件名，设 **Countdown (s)** 为 **3**。点 **Start** 并选记事本后，主界面应依次显示 **Recording starts in 3 s**、**2 s**、**1 s**。倒数结束才打开 Windows 授权，确认记事本后录制开始。点 **Stop** 检查成片，换一个文件名再用 **5** 重试。选择 **0** 会直接进入授权。

用户复验录制页 **Browse…** 时，使用 `work/delivery/wpsrecorder-basic-0.0.1-win-x64-browse-fix.zip`。打开新解压目录的 `exe_cli/wpsrecorder.exe`，在 **Video output** 旁点 **Browse…**，选择可写目录和一个新的 MP4 文件名。确认主窗口回填路径，再录制一个测试窗口并停止，核对生成文件能播放。此前本机用户已确认直接填路径录制、内置播放及剪辑导出可用。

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
