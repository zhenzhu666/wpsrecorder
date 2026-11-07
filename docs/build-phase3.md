# Phase 3 构建与复核

Phase 1 和 Phase 2 已经用户验收。Phase 3 的产物为 Windows x64 静音 MP4 录制 CLI 和本地测试驱动。
本阶段状态见[项目状态](../PROJECT_WORKFLOW.md)，实际结果见[验证报告](bootstrap-verification.md#phase-3-最薄录制闭环)。

## 构建

在项目根目录执行。继续使用已验证的 Qt 5.15.11、MSVC 19.44、Windows SDK 10.0.26100.0 和项目内 FFmpeg 依赖。

```powershell
$ff = (Resolve-Path 'work/dependencies/ffmpeg/ffmpeg-n9.0-latest-win64-gpl-shared-9.0').Path
$qt = 'D:/2026_jinshan/thirdparty_install/vcpkg/installed/x64-windows'
$py = 'D:/Dev/study-bookmarks-workspace/toolchains/sdd-pilot/spec-kit/Scripts/python.exe'
cmake -S src -B work/build-phase3-clean -G 'Visual Studio 17 2022' -A x64 -DFFMPEG_ROOT="$ff" -DVCPKG_INSTALLED_ROOT="$qt" -DPython3_EXECUTABLE="$py"
cmake --build work/build-phase3-clean --config Release --parallel 1 -- /nr:false
```

## 安全复跑

在 Windows 登录会话的普通 PowerShell 运行。受限执行器可能拒绝创建本地命名管道或调用 WGC。

```powershell
ctest --test-dir work/build-phase3-clean -C Release --output-on-failure
ctest --test-dir work/build-phase3-clean -C Release -R '^phase3.wgc_test_window$' --output-on-failure -V
& $py -B tools/phase1/check_regression.py --phase 3
```

- `phase3.synthetic_mp4` 生成两个 10 秒样例，通过 ffprobe 核对结构、时长和帧数，并完整解码检查颜色顺序。
- `phase3.cli_contract` 用实际 CLI 检查版本与空闲状态，用同一套入口、独立测试命名空间和合成帧后台驱动检查定时录制、并发开始、查询和收尾。
- `phase3.wgc_test_window` 在探针进程内创建临时纯色窗口，仅按该窗口句柄采集并验证内容，不读桌面其他窗口。Windows 拒绝采集时，此项直接失败。
- `ctest --test-dir work/build-phase3-clean -C Release -E '^phase3.wgc_test_window$' --output-on-failure` 单独复跑无需 WGC 的检查。

安全检查 CLI 可直接运行以下命令：

```powershell
$cli = '.\work\build-phase3-clean\Release\wpsrecorder_cli.exe'
& $cli --version
& $cli --status
```

## T009 全屏测试桌面

生产 CLI 的 `--record` 和 `--start` 会采集当前主显示器。采集前由用户准备并确认测试桌面。

1. 在运行项目的 Windows 登录会话保持桌面解锁。关闭显示真实资料的窗口、聊天应用和可能在主屏弹出内容的通知来源。
2. 在主显示器用 Edge 打开[本地合成测试页](../tests/integration/fixtures/t009-display.html)，按 F11 全屏。确认红绿交替，屏幕四角标记 01–04 都可见，画面只含测试页。 [Edge 键盘快捷键](https://support.microsoft.com/en-us/edge/keyboard-shortcuts-in-microsoft-edge)
3. 从手机或副屏回复“主屏已就绪，可以开始 T009”。保持主屏全屏、解锁和无弹窗，直到收到测试结束通知。只有一个屏幕且无法用其他设备回复时，先安排单屏启动方式。
4. 确认后做一次短时静音 MP4 采集。检查完整解码、红绿画面变化和四角内容，记录输出参数、返回码和哈希，再运行阶段回归。样例和日志保存在本项目。
合成样例和原始日志分别位于 `work/runs/phase3/recording/`、`work/runs/phase3/cli/` 和阶段日志目录。测试数据、可执行文件和 DLL 均为本地产物。
