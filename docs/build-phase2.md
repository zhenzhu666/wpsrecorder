# Phase 2 构建与阶段验收入口

仅实现参数检查、同一对象线程安全会话状态迁移、独占新建文件接口；不录屏、不采集设备，不启动产品GUI/CLI。
Phase 1已由用户验收通过，FFmpeg解码+Qt输出方案已接受。Phase 2用户验收仍需明确确认。

## 构建与完整回归

在项目根运行，依赖与Phase 1相同；不修改PATH/ACL或全局设置：

```powershell
$ff = (Resolve-Path 'work/dependencies/ffmpeg/ffmpeg-n9.0-latest-win64-gpl-shared-9.0').Path
$qt = 'D:/2026_jinshan/thirdparty_install/vcpkg/installed/x64-windows'
$py = 'D:/Dev/study-bookmarks-workspace/toolchains/sdd-pilot/spec-kit/Scripts/python.exe'
cmake -S src -B work/build-phase2 -G 'Visual Studio 17 2022' -A x64 -DFFMPEG_ROOT="$ff" -DVCPKG_INSTALLED_ROOT="$qt" -DPython3_EXECUTABLE="$py"
cmake --build work/build-phase2 --config Release --parallel 1 -- /nr:false
ctest --test-dir work/build-phase2 -C Release --output-on-failure
& $py -B tools/phase1/check_regression.py --phase 2
```

CTest包含Phase 1的三个回归入口及phase2.foundation；基础测试为18项GTest。
构建仍只承诺本机串行Release，未扩展Debug、多配置部署、并行依赖复制或其他Windows版本。
基础测试的工作目录由CTest限制为项目work/runs/phase2，所有QTemporaryDir关闭自动清理，保留输入与结果；请通过CTest运行。
该目录的foundation-tests.xml包含逐项结果、合成文件目录和旧文件前后SHA256。

## 本阶段可以检查什么

- Options：默认有效配置；非法/非有限数值、奇数及危险尺寸、未知格式/音源/目标、格式后缀冲突、缺少目标元数据、非法路径和既有文件拒绝。
- Session：合法迁移、乱序/重复操作拒绝、倒计时取消、停止/错误后的清理确认、错误保留及32线程开始只有一个成功。
- Output：中文/空格文件创建、保持打开句柄、不覆盖既有内容、非法路径拒绝、路径被抢占后的保护、16线程新建只有一个成功。
- 文件创建最终用QFile NewOnly由系统裁决，不靠一次exists检查消除竞争；后续编码必须使用返回的打开句柄。

这里只检查状态模型，没有真实倒计时、暂停时钟、资源关闭、编码排空或跨进程单实例。
真实权限拒绝、磁盘满和网络文件系统故障未注入；不通过修改ACL或全局环境凑测试。
对应函数和调用约束在specs/001-recording-mvp/data-model.md，实际验证记录集中在bootstrap-verification.md的Phase 2章节。

## 范围和停止点

Phase 2完成后保留本地阶段提交、日志及样例，等待用户验收；不执行T005，不进入Phase 3，不自动合并main或推送。
