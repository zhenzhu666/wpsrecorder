# 续作、未来运行与恢复入口

Phase 1 和 Phase 2 已经用户验收。当前复跑命令见 [Phase 3 构建入口](../../docs/build-phase3.md)，实际结果见阶段验证报告。

## 现在可以核对的材料

先读根AGENTS.md、PROJECT_WORKFLOW.md、工程宪法、spec.md、plan.md及docs/acceptance.md。
已安装原生 Spec Kit 1.2.3，项目技能在 .agents/skills/，不是手工仿制流程。
活动特性本地指针 .specify/feature.json 被原生规则忽略；换检出时可在当前PowerShell进程显式设置：

```powershell
$env:SPECIFY_FEATURE_DIRECTORY = 'specs/001-recording-mvp'
python -B .specify/scripts/python/check_prerequisites.py --json --require-spec --require-tasks --include-tasks
```

这里只设当前进程变量，不改全局环境。返回前置材料路径不证明功能完成。
原生 Spec Kit 管理 MVP 需求、计划、任务及实施前置检查。
状态和当轮实际证据见 PROJECT_WORKFLOW.md 及 docs/bootstrap-verification.md。

## 用户授权实施后的顺序

1. 执行research.md探针，依赖仅准备在work/dependencies/，记录来源、版本和哈希；旧安装只读。
2. 写失败测试，建立合成输入→FFmpeg库→MP4闭环，再接干净测试画面。
3. 依tasks.md扩展，实际测试通过才勾完成；完整B1-B6才是MVP。
4. 基础通过后才初始化OpenSpec、建立已验证基线与映射、哈希冻结Spec Kit；之后按OpenSpec交付进阶和维护。

## 当前构建与验收入口

按 [Phase 3 构建入口](../../docs/build-phase3.md) 复跑。先检查合成媒体结构及完整解码，再验证专用测试窗口。
真实音视频和全屏测试另行安排授权，真实录制样片单独验收。

## Git、私有备份和隔离恢复

文档基线本地提交不代表产品MVP通过。完整产品里程碑验证后才按授权精确核验/创建同名私有GitHub远程、审查后推送并核对SHA。
模型、媒体和work/不由Git备份；用清单记录输入/资源版本与SHA256，另存项目内可恢复副本，必要时再确认项目外备份位置。
后续保留MVP、OpenSpec基线、维护版本代码检查点；输入清单与运行证据配对。
恢复先验证目标确在本项目work/recovery/且不存在，再从Git导出旧/新版本到不同隔离目录；
匹配各自合成输入、依赖锁和参数，分别运行并比较预期。不得reset当前树，不移动/覆盖原始输入。
本轮仅保存启动器快照，尚未做上述产品恢复演练。

## 停止与最终验收

当前 Phase 3 交用户复核。Phase 4 需要新的阶段指令。
后续运行说明、验证报告、恢复结果和复用入口齐全后带用户统一验收；用户明确通过才更新验收状态，之后停止。
