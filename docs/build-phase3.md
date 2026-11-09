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

## T009 会话预检

在准备录屏之前，从目标 Windows 的本地桌面登录。手动打开普通 PowerShell，从项目根目录运行下面的 x64 探针。它只尝试创建主显示器捕获目标，退出前不会启动捕获会话或读取帧。

```powershell
& .\work\runs\phase3\t009-readiness-20261108\t009_access_probe.exe
$LASTEXITCODE
```

- 出现 `CreateForMonitor=0x00000000` 且退出码为 `0`，可进入下一节的合成桌面录制测试。实际帧交付还需要通过录制和解码验证。
- 出现 `0x80070005` 表示当前调用被拒绝。单独的 `WGC_IsSupported=1` 只能说明 API 报告受支持。
- 可以用 Win+R 打开 `ms-settings:privacy-graphicscaptureprogrammatic`，查看截图权限是否被禁用或由组织管理。页面是否可用因 Windows 版本和配置而异。 [Microsoft Windows 设置页面](https://learn.microsoft.com/en-us/windows/apps/develop/launch/launch-settings)
- 如果本机普通登录会话仍失败，优先用一台已有的 Windows 11 x64 电脑，在本机屏幕前登录并运行同一探针。先只复制探针 EXE，其 MSVC 运行库已静态链接，不依赖项目的 Qt 或 FFmpeg。探针通过后再在目标环境准备项目的构建依赖、主屏合成页和回归入口。虚拟机是否可用也以实际探针输出为准。

请回报 `CreateForMonitor=` 所在行和退出码。如果是另一台机器，再附 Windows 版本。预检通过且合成桌面准备好后，继续单屏采集和阶段回归。

## 本机 WGC 选择器对照

当程序式预检返回 `0x80070005` 时，可以对照 Windows 的交互选择流程。从普通 PowerShell 运行：

```powershell
& .\work\runs\phase3\t009-picker-20261108\build\Release\t009_picker_probe.exe
$LASTEXITCODE
```

先在探针提示框点确定，再在 Windows 选择器中选择项目自有窗口 T009 WGC Picker Probe 并确认。探针只读取捕获目标的尺寸，无录制行为。 [Microsoft 桌面应用选择器说明](https://learn.microsoft.com/en-us/windows/apps/develop/ui/display-ui-objects)

- `picker_result=allowed` 且退出 0 表示用户选择能获得目标，可在合成桌面上进一步验证 WGC 采集和编码。
- `picker_result=canceled`、`picker_result=timeout_or_closed` 或 `picker_hresult` 需连同窗口实际表现和退出码记录。空目标不足以确定系统拒绝的具体原因。

这项对照只覆盖交互式授权。正式 CLI 仍需验证它使用的 `CreateForMonitor` 路径。

若选择器能返回目标，可在同一桌面验证合成窗口的实际 WGC 采集。在项目根目录完成 Release 构建后，运行：

```powershell
& $py -B tests/integration/test_capture.py "$PWD/work/build-phase3-clean/Release/capture_probe.exe" $ff "$PWD/work/runs/phase3/t009-picker-media" --picker
```

在系统选择器中选择 `wpsrecorder synthetic capture fixture`。探针核对窗口名、尺寸和纯色帧，只将匹配的帧交给现有编码器。独立测试检查 MP4 的尺寸、帧率、完整解码和红绿变化。主显示器全屏仍需单独验证。

也可在已清理且明确授权的单显示器环境中测试选择器的全屏路径：

```powershell
& $py -B tests/integration/test_capture.py "$PWD/work/build-phase3-clean/Release/capture_probe.exe" $ff "$PWD/work/runs/phase3/t009-picker-display" --picker-display
```

只在系统选择器中选择整个主屏。若只有窗口可选，取消。探针会核对目标尺寸并将自有图案覆盖主屏，画面离开前台或出现不匹配像素就终止。成功时独立解码应得到 1280×720、15 fps、90 帧，四角标记可见且有红绿交替。该结果对应选择器授权的全屏路径，正式 CLI 使用的 `CreateForMonitor` 仍需单独验证。

## 正式 CLI 的选择器授权录制

T009 在本机采用用户确认的正式 CLI 交互授权路径。普通 PowerShell 在项目根运行：

```powershell
& .\work\build-phase3-clean\Release\wpsrecorder_cli.exe --record --pick-display --duration 6 --output .\work\runs\t009-picker.mp4 --res 1280x720 --fps 15 --audio none
```

单屏合成回归入口如下。先清理测试桌面，程序会显示自有全屏合成图案。点击「Choose the primary display」，在 Windows 选择器里选整个主屏并确认。

```powershell
& $py -B tests/integration/test_capture.py "$PWD/work/build-phase3-clean/Release/capture_probe.exe" $ff "$PWD/work/runs/phase3/t009-cli-picker" --cli-display "$PWD/work/build-phase3-clean/Release/wpsrecorder_cli.exe"
```

## T009 全屏测试桌面

生产 CLI 的 `--record` 和 `--start` 会采集当前主显示器。采集前由用户准备并确认测试桌面。

1. 在运行项目的 Windows 登录会话保持桌面解锁。关闭显示真实资料的窗口、聊天应用和可能在主屏弹出内容的通知来源。
2. 在主显示器用 Edge 打开[本地合成测试页](../tests/integration/fixtures/t009-display.html)，按 F11 全屏。确认红绿交替，屏幕四角标记 01–04 都可见，画面只含测试页。 [Edge 键盘快捷键](https://support.microsoft.com/en-us/edge/keyboard-shortcuts-in-microsoft-edge)
3. 从手机或副屏回复“主屏已就绪，可以开始 T009”。保持主屏全屏、解锁和无弹窗，直到收到测试结束通知。只有一个屏幕且无法用其他设备回复时，先安排单屏启动方式。
4. 确认后做一次短时静音 MP4 采集。检查完整解码、红绿画面变化和四角内容，记录输出参数、返回码和哈希，再运行阶段回归。样例和日志保存在本项目。
合成样例和原始日志分别位于 `work/runs/phase3/recording/`、`work/runs/phase3/cli/` 和阶段日志目录。测试数据、可执行文件和 DLL 均为本地产物。
