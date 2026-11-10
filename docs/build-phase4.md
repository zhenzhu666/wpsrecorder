# Phase 4 运行与验证

沿用 [Phase 3 构建环境](build-phase3.md) 的 Qt、FFmpeg、MSVC 和 Python 配置。本阶段在同一个 Release 构建目录复跑，生成 GUI `wpsrecorder.exe` 和 CLI `wpsrecorder_cli.exe`。

```powershell
cmake --build work/build-phase3-clean --config Release --parallel 1 -- /nr:false
ctest --test-dir work/build-phase3-clean -C Release --output-on-failure
```

在已清理并授权的桌面，打开 `work/build-phase3-clean/Release/wpsrecorder.exe`，选 MP4 输出、音源和倒计时，再从 Windows 选择器确认主屏。录制中可暂停、继续或停止。CLI 的 `--status` 和 `--stop` 操作同一个录制进程。

只需一次合成复跑时，使用下面的入口。测试不读取真实麦克风、系统播放内容或用户窗口。

```powershell
ctest --test-dir work/build-phase3-clean -C Release -R '^phase4\.' --output-on-failure
```

合成音视频样片和结果在 `work/runs/phase4/audio/`，GUI 共用会话结果在 `work/runs/phase4/gui/`。交互步骤见 [GUI 验收说明](../tests/acceptance/gui.md)。已有的程序式 WGC 直接采集项依赖本机权限。
