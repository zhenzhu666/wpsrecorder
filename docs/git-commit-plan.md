# Git 分阶段提交计划

每个 Phase 开始前明确本阶段的提交批次。每批对应一项可独立复查的成果，把实现、对应测试和必要说明放在同一个提交里。任务范围与验收条件见 [阶段任务](../specs/001-recording-mvp/tasks.md) 和 [验收矩阵](acceptance.md)，阶段进度见 [项目状态](../PROJECT_WORKFLOW.md)。

## 已发生的提交

下表按当前 Git 历史整理。Phase 1、2、5、6、7 各以一个主要实现提交落地，Phase 3、4、8 已按实现、真机补测或验收记录分批。

| 阶段 | 已有提交 | 可复查的进展 |
|---|---|---|
| 初始化 | `038715c` → `8eb2d45` | 原生 Spec Kit、项目规范及 Phase 闸门 |
| Phase 1 · T001–T002 | `733af4d` | 依赖锁定、五格式探针和最小构建工程 |
| Phase 2 · T003–T004 | `fe1bfc4` | 参数、会话状态、不覆盖文件规则及测试 |
| Phase 3 · T005–T009 | `8ba2a18` → `f3f0aae` → `ceb40eb` → `a0f0766`（关键提交） | 合成录制与 CLI → Windows 选择器接入 → 实录证据 → T009 用户验收 |
| Phase 4 · T010–T013 | `0c29db4` → `86b8fc1` → `ec4c2ab` | 音频时间线和 GUI 共用会话 → 十分钟合成补测 → 真音频端点证据 |
| Phase 5 · T014–T016 | `3be64f5` | 窗口与区域录制、截图、设置 |
| Phase 6 · T017–T021 | `4295cf5` | 格式、播放和剪辑 |
| Phase 7 · T022–T027 | `3b53a25` | 异常处理、稳定性和便携交付 |
| Phase 8 · T028 | `01cb0f7` → `a44ab4d` → `2131ce8` | 闸门证据与本机补测 → 中文版码率 → 基础版本机用户验收 |
| Phase 8 · T029–T030 | `27badd6` → `bc83999` | OpenSpec 基线与冻结 → 严格校验和产品回归 → [私库推送核对](handoff.md) |

## 后续提交批次

表中消息是拟用的 commit subject，依表内顺序落地。每批的验证结论写进对应阶段证据。Phase 9A–9C 的功能批次在正式启动各阶段时按 OpenSpec 提案细化。

| 阶段 | 批次及拟用提交信息 | 提交条件 |
|---|---|---|
| Phase 8 · T028 | [基础强化批次 A–E](phase8-hardening-plan.md) → `docs(p8): record MVP acceptance evidence` | 逐批验证并提交。核对最终包哈希、独立 Windows CLI、GUI 播放与导出及本机用户验收，完整 B1–B6 证据齐备后建立 MVP 检查点 |
| Phase 8 · T029 | `docs(p8): hand off MVP baseline to OpenSpec` | 闸门通过。验证基线、需求与测试映射、Spec Kit 冻结哈希及宪法入口 |
| Phase 8 · T030 | `docs(p8): record MVP release verification` | OpenSpec 严格校验通过、产品回归满足验收条件。推送前检查提交范围和目标仓库私有性，按已授权条件推送后核对远程与本地 SHA 并保留证据 |
| Phase 9A · T031 | `docs(p9a): propose recording enhancements` → `feat(p9a): add floating controls` → `feat(p9a): add camera overlay` → `feat(p9a): add drawing annotations` → `docs(p9a): archive recording enhancements` | 分别验证悬浮条控制、摄像头叠加、画笔清除与合成。整体回归及严格校验通过后原生归档 |
| Phase 9B · T032 | `docs(p9b): propose offline subtitles` → `feat(p9b): generate offline Chinese subtitles` → `feat(p9b): edit and burn subtitles` → `docs(p9b): archive offline subtitles` | 分别验证离线模型与识别结果、字幕编辑和烧录。干净环境复测及严格校验通过后原生归档 |
| Phase 9C · T033 | `docs(p9c): propose offline narration` → `feat(p9c): synthesize narration offline` → `feat(p9c): mix and export narration` → `docs(p9c): archive offline narration` | 分别验证音色、语速与音量，以及混音、超长输入和导出。干净环境复测及严格校验通过后原生归档 |
| Final · T034 | `docs(final): propose recorder maintenance` → `fix(final): <实际问题与修复>` → `docs(final): archive recorder maintenance` | 实际问题先复现，修复后通过专项和产品回归，再严格校验并原生归档 |
| Final · T035 | `docs(final): verify isolated recovery` | 两套隔离目录分别运行配对版本，记录代码与输入哈希、命令及结果 |
| Final · T036 | `docs(final): prepare recorder handoff` → `docs(final): record user acceptance` | 前一批交付运行说明、验证报告与复用入口，后一批在用户明确确认后记录验收 |

## 提交与查看

- 阶段开工时先记基线 SHA、批次和验证入口。非平凡实现先跑失败测试，验证通过后只暂存本批文件。失败证据可单独提交文档，消息和记录应明确写出失败或待验证状态。
- 阶段收尾时在现有阶段报告记首尾 SHA、各批验证结果及待验收项。远程推送以已验证的完整里程碑为单位，保留各批提交及祖先链，便于逐步查看项目进展。
- 在当前阶段分支用 `git log --graph --oneline --decorate HEAD` 查看完整演进。用 `git log --reverse --oneline <基线SHA>..<阶段尾SHA>` 查看单个阶段，用 `git show --stat <SHA>` 查看单批改动。
