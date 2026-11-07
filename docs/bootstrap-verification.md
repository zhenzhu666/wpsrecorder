# 初始化与规划材料验证报告

日期：2026-11-07，Asia/Shanghai。该报告不证明产品功能可用。

## 范围与当前结果

已用指定init_project.py排他创建新目录，再运行本机原生Spec Kit初始化；本轮仅项目与文档。
本地Git独立于chenyulin课程仓库。没有src/产品代码、EXE、模型、录制样例或产品测试。
未初始化OpenSpec；未访问团队、未向学校仓库提交、未创建或推送远程。

## 实际命令（均在本项目内执行或仅对来源只读）

```powershell
& 'D:\Dev\study-bookmarks-workspace\toolchains\sdd-pilot\spec-kit\Scripts\python.exe' -B 'D:\Dev\study-bookmarks-workspace\project-starter\init_project.py' 'D:\2026_jinshan\ClassExamProject\wpsrecorder' --name 'wpsrecorder 屏幕录制工具' --description 'Windows 桌面屏幕与音频录制、预览剪辑、字幕和离线旁白工具'
& 'D:\Dev\study-bookmarks-workspace\toolchains\sdd-pilot\spec-kit\Scripts\specify.exe' init --here --force --non-interactive --integration codex --integration-options='--skills' --script py --ignore-agent-tools
git init --initial-branch=main .
python -B .specify/scripts/python/resolve_template.py constitution-template --json
python -B .specify/scripts/python/create_new_feature.py --json --short-name recording-mvp --number 1 'Windows wpsrecorder：完整 B1-B6 MVP，全部进阶为后续 OpenSpec 迭代；本轮只落盘需求与设计'
python -B .specify/scripts/python/setup_plan.py --json
python -B .specify/scripts/python/setup_tasks.py --json
```

上述python原生脚本实际使用第一条中的专用Python绝对路径；示例中的python为同一命令的短写，原始输出在work/bootstrap/。
--force只用于刚刚生成的项目骨架；调用前保留README/AGENTS/.gitignore的启动器快照，未覆盖用户既有目录。
初始化成功退出0；Spec Kit 1.2.3此模式不自动初始化Git，故单独执行Git命令。
首次初始化后的附加查看误查不存在的.codex/、未建Git时查询状态得到错误；初始化本身退出0，错误未当功能失败或通过。
第一次文档补丁因同文件重复操作被工具拒绝，无产品修改；随后仅替换本轮生成的spec/plan模板，未覆盖用户编辑。

## 核对到的环境

| 工具/来源 | 实际核对结果 | 限制 |
|---|---|---|
| Git | 2.55.0.windows.5 | 独立新仓库，当前main |
| Python | 3.14.7 | 原生工具专用解释器已执行 |
| Spec Kit | 1.2.3 | 初始化及原生模板/前置脚本可执行，不是产品完成 |
| OpenSpec | 1.15.0 | 只读版本，尚未初始化 |
| CMake | 3.28.1 | 产品构建未执行 |
| MSVC | cl文件版本19.44.35229.0 | 编译/链接未执行 |
| Windows SDK | 10.0.26100.0 | 目标平台最低版本未实测 |
| Qt | qmake实际返回5.15.11，Multimedia库/插件存在 | 五格式播放未验证 |
| GoogleTest | vcpkg记录1.14.0 | 产品测试未创建 |
| Node/npm | v24.20.0 / 11.19.0 | 不作为产品运行依赖 |
| FFmpeg/语音模型 | 预期位置和PATH未发现FFmpeg；语音依赖未准备 | 后续项目内探针锁版本 |

权限：目标原不存在，父目录及项目已实际创建，原生工具写入本目录成功。
未改全局配置/ACL/PATH/执行策略。外部启动包Git只读查询经审批完成；硬件CIM查询受限，无可靠性能硬件结论。
课程仓库预检干净；启动包预检干净，版本85b61dccbf2a345f5d9ea20893032c2439e6b255。
GitHub连接账号zhenzhu666，连接器可见搜索未返回同名仓库，不据此证明不存在或具有创建权限。

## 来源哈希与原生材料

- 原PDF SHA256：82e5569d0a05c9abcd8017e74d854b066ff63c014ddda134500369105d3c1a1c。
- 启动器 SHA256：6ecbd1493316d4d6fedb2d85c0a1ed8b46bfbe39b9d8f7f19f1bbc2a3952d011。
- 复用指南 SHA256：73ac31c393dab0b6908e99c5d7b6c9a543b8c5996acc9ff3c0d8d7097c5a3169。
- [原生文件清单](upstream-manifest.json)：初始化后对27个原生技能/脚本/模板记录SHA256，用于后续确认未改写。
- 工程宪法：从原生解析模板建立1.0.0，2026-11-07制定；只管理工程原则，无残留占位符。模板层不修改。
- 原生extensions.yml不存在，constitution/specify/plan/tasks前后扩展钩子均不适用。

## 设计复核与待执行检查

已完成一次只读子代理对需求、计划和宪法的设计复核，不是代码审查或功能验证。
发现并补齐：后台生命周期、逐格式中间容器/恢复矩阵、完整离线模型资源与断网验收。
CLI契约、验收和研究文件已纳入。第二轮只读一致性复核发现基础安装误依赖进阶模型，已将R8拆为R8a基础安装和R8b进阶断网资源，T026只依赖R8a。
首次文档映射检查无法识别省略前缀的逗号列表，已将六个需求引用展开为完整ID，不改变需求内容；随后重跑检查。

| 检查 | 本轮状态 |
|---|---|
| 原生前置材料解析、任务发现 | 退出0，定位001-recording-mvp及research/data-model/contracts/quickstart/tasks |
| 文档链接、需求映射、占位符与任务格式 | 14份文档、18处本地链接、30项需求、36项未勾选任务检查通过；需求质量自查12/12 |
| 原生技能/脚本/模板哈希 | 27份工作区文件及暂存Git blob均与清单一致 |
| 忽略规则、敏感内容及暂存内容检查 | 8类忽略样例通过；52个暂存文件无二进制/媒体/模型/work产物，有限凭据模式扫描0命中，差异检查通过 |
| 产品构建、录制、播放器、剪辑、AI | 未运行、未实现 |
| 私有远程创建/推送 | 未执行；当前不是产品里程碑 |
| 用户功能验收 | 未开始 |

本轮检查原始输出与启动器快照留在work/bootstrap/，被Git忽略。此报告保留可提交的结论，避免把临时日志当交付源码。

## 文档验证命令与退出结果

```powershell
python -B .specify/scripts/python/check_prerequisites.py --json --require-spec --require-tasks --include-tasks
python -B work/bootstrap/check_documents.py
git check-ignore work/bootstrap/starter-init.txt bin/wpsrecorder.exe delivery/student.zip models/asr.onnx .env recording.mp4 audio.wav
git diff --cached --check
python -B work/bootstrap/check_staged.py
```

实际均使用本报告开头的专用Python，最终结果退出0。一次性文档核对脚本及JSON留在work/bootstrap/，没有作为产品测试提交。
check_documents检查现有链接、30项FR/AR映射、全部36个任务未开始、原生哈希及无src/产品测试/OpenSpec；
check_staged核对暂存文件类型、有限凭据模式、Git blob原生哈希及可用提交身份，不记录用户邮箱。
.gitattributes只作用本仓库，原生技能/脚本/模板按原始字节保存，防止换行转换破坏哈希；未修改全局Git设置。
本轮为本地文档基线提交，非产品MVP里程碑；不创建远程或推送。准确提交标识由Git历史和本地回执给出，不把提交自身SHA写进自身内容。
