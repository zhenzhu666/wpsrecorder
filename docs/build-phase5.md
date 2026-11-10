# Phase 5 运行与验证

沿用 [Phase 3 构建环境](build-phase3.md)。在项目根目录运行。

```powershell
cmake --build work/build-phase3-clean --config Release --parallel 1 -- /nr:false
ctest --test-dir work/build-phase3-clean -C Release --output-on-failure
```

打开 `work/build-phase3-clean/Release/wpsrecorder.exe`。录制范围可选主屏、窗口或主屏矩形区域。区域在主屏拖选后，从 Windows 选择器确认主屏。窗口先在应用中指定，再在选择器确认同一窗口。同名同尺寸的窗口需先改名或改尺寸。交互选择时，主屏和其他同尺寸显示器无法区分会提示退出。窗口最小化后会暂停，恢复窗口后点击 **Resume**。窗口关闭时自动完成 MP4 收尾。

在空闲或录制中点击 **Screenshot** 保存 PNG。空闲时会先确认捕获目标，录制中沿用当前范围。保存设置后，下次启动恢复默认输出目录、分辨率、帧率、音源和倒计时。留空 MP4 文件名并设置默认目录时，应用会为每次录制生成唯一文件名。

自动回归用合成图案验证区域视频和截图，产物在 `work/runs/phase5/scope/`。手工复测按 [窗口与区域](../tests/acceptance/capture.md) 和 [截图与设置](../tests/acceptance/settings.md) 操作。执行真实主屏检查前，桌面需仅显示已授权的合成内容。

已录的纯色窗口样片和回归记录见 [阶段报告](bootstrap-verification.md#phase-5-范围截图与设置)。程序式 WGC 测试依赖系统权限，本机交互测试使用 Windows 选择器。
