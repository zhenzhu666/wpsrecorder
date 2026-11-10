# Phase 8 干净 Windows 验收

在没有安装开发工具的独立 Windows 10/11 x64 上，将 Phase 7 交付 ZIP 解压到新的可写目录。进入解压后的根目录，确保 `exe_cli/wpsrecorder_cli.exe` 存在。

1. 从这个目录打开 **Windows PowerShell**。将 [验收命令](../tests/acceptance/clean_windows.ps1) 全部复制并粘贴运行。命令只录自己创建的红绿窗口，不采集全屏和声音，不改系统设置。
2. 等到终端显示 `clean-windows.json` 路径。若出现 `0x80070005` 等错误，保留原始结果。
3. 双击 `exe_cli/wpsrecorder.exe`。点 **Playback and editing**，逐一打开刚生成的 MP4、MOV、AVI、FLV，确认能播放。选一个区间用 **Export interval** 另存，并打开导出文件。若录制被拒，仍可打开 ZIP 自带 `sample/` 的实录或 `work/runs/phase8/clean-playback-inputs.zip` 内四个合成格式样片，单独记录 GUI 安装和预览结果。
4. 回传 `clean-windows.json`，并说明四种格式播放和另存各自是否成功。只有生成的测试媒体需要进一步检查时才提供媒体。

这次记录区分独立机器上的真实程序式 CLI、GUI 启动、内置预览及导出。开发机的干净 PATH 结果单独保存。

## 本机补测

`tests/integration/test_native_soak.py` 通过已授权的 Windows 选择器录制专用合成窗口和系统回环，持续 600 秒。它用三个闪光和 880 Hz 测试音测量同步，并保存一次活动截图。运行时须暂停其他音频。

`tests/integration/test_native_region_mix.py` 在专门清理、用户明确授权的单屏上短测。主屏只显示项目合成画面，采集矩形、鼠标指针、默认麦克风和测试音。录制前必须得到对应授权。

离屏 GUI 框选和跨进程设置检查可以独立运行。

```powershell
ctest --test-dir work/build-phase8 -C Release -R '^phase8.gui_settings$' --output-on-failure
```

阶段证据和输入哈希保存在 `work/runs/phase8/`，闸门状态见 [验收矩阵](acceptance.md#phase-8-基础-mvp-闸门)。
