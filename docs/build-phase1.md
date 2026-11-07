# Phase 1 构建和验收入口

历史说明：本页对应已验收的733af4d基线；后续源码已包含Phase 2，当前构建请看build-phase2.md。
文中的3/3是Phase 1当时结果，不意味着当前HEAD的CTest只有三项。

这里只构建依赖/格式/播放路径探针，不生成录屏产品、不采集屏幕或设备。
已有Qt/GoogleTest安装只读；FFmpeg包和所有运行产物在本项目work/。不修改PATH/注册表/全局配置。

## 前提与版本

需要Windows x64、MSVC 19.44、Windows SDK 10.0.26100.0、CMake 3.28.1、Python 3.14、
Qt 5.15.11及GoogleTest 1.14.0。已测试版本与63份输入SHA256见dependencies.lock.json。
FFmpeg采用官方页面链接的BtbN GPL共享构建，实际版本n9.0.2-47-gb204e94e90-20261106。
保留下载包LICENSE.txt及构建配置；尚未分发，最终打包前须核对所选依赖的许可和对应资料。

下载记录的URL带latest字样，内容可能漂移；重取必须匹配锁中SHA256，不能按文件名信任新版。
归档已留work/dependencies/ffmpeg-win64-gpl-shared.zip，SHA256为
a8441ea7c43613d130633aa7e72875906c033b8da17d00e0e97364413c6cb38d。
解压前验证路径不越界；解压目录不得已存在，不覆盖用户文件。
锁中的Qt/GoogleTest根路径是本机来源提示，不是可移植安装承诺；换机需提供匹配文件的只读前缀并重新核验锁。

## 实际构建命令

在项目根目录执行：

```powershell
$ff = (Resolve-Path 'work/dependencies/ffmpeg/ffmpeg-n9.0-latest-win64-gpl-shared-9.0').Path
$qt = 'D:/2026_jinshan/thirdparty_install/vcpkg/installed/x64-windows'
$py = 'D:/Dev/study-bookmarks-workspace/toolchains/sdd-pilot/spec-kit/Scripts/python.exe'
cmake -S src -B work/build-phase1 -G 'Visual Studio 17 2022' -A x64 -DFFMPEG_ROOT="$ff" -DVCPKG_INSTALLED_ROOT="$qt" -DPython3_EXECUTABLE="$py"
cmake --build work/build-phase1 --config Release --parallel 1 -- /nr:false
```

本机并行MSBuild曾停在检查构建系统，未证实根因；终止该次构建后，串行且禁用节点复用能完成。
本仓库命令采用已验证的串行方式，不更改系统MSBuild设置。工程使用/utf-8，不改FFmpeg头文件解决代码页警告。
构建后prepare_runtime.py只在本项目work/下复制探针的DLL依赖闭包和Qt插件，不写入既有安装。

## 合成输入与检查

首次创建参考样例：

```powershell
& $py -B tools/phase1/generate_samples.py --ffmpeg-root "$ff"
ctest --test-dir work/build-phase1 -C Release --output-on-failure
```

生成器拒绝已存在的media目录。当前样例已保留，复核时直接运行CTest，不删除或覆盖原样例。
样例为640x360、30fps、10秒testsrc2加880Hz合成音；WAV只有声音。它们不是屏幕录制样片。
FFmpeg命令行只作参考编码和独立全解码检查；实际产品编码链路仍须T006实现。
三项CTest入口包含2个GoogleTest和6个Python方法，验证库互操作、63文件哈希、五格式结构/全解码、四格式原生解码/seek/Qt图像输出，以及错误依赖目录/篡改文件拒绝。
哈希按本次CMake实际传入的FFmpeg与Qt前缀检查，不信任锁中的旧路径提示；CMake也限制解析到的Qt/GTest及FFmpeg库属于指定前缀。

当前探针位于work/build-phase1/Release/：

- dependency_probe.exe：打印实际加载的Qt/FFmpeg和编码器/封装信息。
- dependency_tests.exe：核对头文件/运行库版本与依赖边界。
- qt_playback_probe.exe：原生Qt后端诊断，需“输入文件 新JSON路径”两个参数；未通过即返回2，不是产品播放器。
- ffmpeg_decode_probe.exe：四视频完整解码、定位5秒、保存Qt合成PNG，需“输入文件 新PNG路径”；不是完整播放器。

Qt诊断的外层执行必须有30秒超时；不允许因负向探针失败而把它报告为通过。
本机Qt原生后端未通过R2，后续选FFmpeg解码+Qt输出；倍速、音量、全屏和音频输出仍由后续Phase 6实现并验收。

## 阶段验收与保留证据

实际日志/命令/样例/图像位于work/runs/phase1/和phase1-preflight/，关键结论见bootstrap-verification.md。
文档/需求映射/原生哈希回归可运行：`python -B tools/phase1/check_regression.py`。
S0原始检查脚本明确断言“没有src/测试”，只保留为开工前历史证据；不把其不适用于当前阶段的断言改成假通过。
Phase 1结束后仅等待用户阶段确认；T003起保持未开始。当前没有私有远程推送或OpenSpec交接。
