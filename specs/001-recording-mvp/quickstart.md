# 续作、未来运行与恢复入口

当前已有Phase 1最小构建工程和依赖探针；尚无录屏GUI/CLI产品。只做T001-T002，不能进入Phase 2。
可运行的当前命令见 [Phase 1构建入口](../../docs/build-phase1.md)，实际结果见初始化验证报告的Phase 1章节。

## 现在可以核对的材料

先读根AGENTS.md、PROJECT_WORKFLOW.md、工程宪法、spec.md、plan.md及docs/acceptance.md。
已安装原生 Spec Kit 1.2.3，项目技能在 .agents/skills/，不是手工仿制流程。
活动特性本地指针 .specify/feature.json 被原生规则忽略；换检出时可在当前PowerShell进程显式设置：

```powershell
$env:SPECIFY_FEATURE_DIRECTORY = 'specs/001-recording-mvp'
python -B .specify/scripts/python/check_prerequisites.py --json --require-spec --require-tasks --include-tasks
```

这里只设当前进程变量，不改全局环境。返回前置材料路径不证明功能完成。
原生技能 speckit-constitution/specify/plan/tasks 管理MVP；当前不执行 speckit-implement。
状态和当轮实际证据见 PROJECT_WORKFLOW.md 及 docs/bootstrap-verification.md。

## 用户授权实施后的顺序

1. 执行research.md探针，依赖仅准备在work/dependencies/，记录来源、版本和哈希；旧安装只读。
2. 写失败测试，建立合成输入→FFmpeg库→MP4闭环，再接干净测试画面。
3. 依tasks.md扩展，实际测试通过才勾完成；完整B1-B6才是MVP。
4. 基础通过后才初始化OpenSpec、建立已验证基线与映射、哈希冻结Spec Kit；之后按OpenSpec交付进阶和维护。

## 后续产品验收命令（尚不可运行）

src/CMakeLists.txt现在只构建依赖探针。下面的产品录制命令仍是计划，不是已执行记录；当前构建应使用Phase 1入口中的完整依赖参数。

```powershell
cmake -S src -B work/build -A x64
cmake --build work/build --config Release
ctest --test-dir work/build -C Release --output-on-failure
.\bin\wpsrecorder_cli.exe --record --duration 10 --output .\work\runs\demo.mp4 --res 1920x1080 --fps 30 --audio none
.\bin\wpsrecorder_cli.exe --status
```

实施时补齐实际依赖参数与产物复制步骤；录制前创建项目内输出父目录并确认测试桌面。
ffprobe检查容器、流、时长；FFmpeg全解码；再在内置播放器人工核对。不是只检查文件存在。
真实音视频采集另授权，样片不是用合成编码文件冒充真实录制。

## Git、私有备份和隔离恢复

文档基线本地提交不代表产品MVP通过。完整产品里程碑验证后才按授权精确核验/创建同名私有GitHub远程、审查后推送并核对SHA。
模型、媒体和work/不由Git备份；用清单记录输入/资源版本与SHA256，另存项目内可恢复副本，必要时再确认项目外备份位置。
后续保留MVP、OpenSpec基线、维护版本代码检查点；输入清单与运行证据配对。
恢复先验证目标确在本项目work/recovery/且不存在，再从Git导出旧/新版本到不同隔离目录；
匹配各自合成输入、依赖锁和参数，分别运行并比较预期。不得reset当前树，不移动/覆盖原始输入。
本轮仅保存启动器快照，尚未做上述产品恢复演练。

## 停止与最终验收

Phase 1检查、回归和本地提交完成后停止，交用户阶段验收；不因长期授权进入Phase 2。
后续运行说明、验证报告、恢复结果和复用入口齐全后带用户统一验收；用户明确通过才更新验收状态，之后停止。
