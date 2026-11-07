# 初始化与阶段验证报告

日期：2026-11-07，Asia/Shanghai。该报告不证明产品功能可用。

说明：以下原有初始化章节记录S0当时的历史状态；最新Phase 1结果在文末，不能用S0的“没有src”等历史结论代替当前进度。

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

## Phase 1：T001-T002 阶段验收包（2026-11-07）

### 完成范围与状态

T001技术工作完成：固定依赖来源/版本/63份文件SHA256，执行R1五格式参考编码与全解码、R2后端调查并完成路线选择。
T002技术工作完成：建立C++17/Qt/FFmpeg/GoogleTest最小CMake工程，实际编译运行、CTest回归及全新构建目录重建通过。
阶段技术检查完成，用户阶段验收待确认；T003及后续任务未开始，不表示基础MVP或产品功能通过。
代码位于phase-1-dependencies分支，不合并main、不设置远程、不推送；本阶段不是完整产品里程碑。

### 依赖与来源

- Qt 5.15.11和GoogleTest 1.14.0只读引用现有vcpkg前缀，未改旧安装。
- FFmpeg为BtbN发布的n9.0.2-47-gb204e94e90-20261106 Windows x64 GPL共享包，下载在本项目work/dependencies/。
- 发布方资产ID717218832，包大小85969469字节，SHA256=a8441ea7c43613d130633aa7e72875906c033b8da17d00e0e97364413c6cb38d，下载实际校验一致。
- docs/dependencies.lock.json记录版本、资产来源、许可类型、63份选用输入的哈希与本机根路径提示；不是整个SDK或完整安全审计。
- MSVC 19.44.35229.0、SDK 10.0.26100.0、CMake 3.28.1、Python 3.14.7；实际验证系统内部版本10.0.26300，最低承诺Windows版本尚未测试。
- 没有修改PATH/ACL/全局Git或执行策略；探针运行所需DLL及Qt插件只复制到项目work/build-*/Release/。

### R1五格式结果

生成命令逐条记录在work/runs/phase1/generation.json，采用外部FFmpeg参考CLI的testsrc2与sine，绝非自写录制引擎或真实屏幕录制。
四视频均为640x360/30fps/10秒，WAV为10秒合成音；输入不涉及真实屏幕、麦克风、摄像头或用户资料。

| 格式 | 实测编码 | ffprobe结构/时长 | 外部完整解码 | 原生库解码及5秒定位 |
|---|---|---|---|---|
| MP4 | H.264/AAC | 通过 | 通过 | 300帧，480000音频样本，5.0秒 |
| MOV | H.264/AAC | 通过 | 通过 | 300帧，480000音频样本，5.0秒 |
| AVI | MPEG-4 Part 2/PCM | 通过 | 通过 | 300帧，480000音频样本，5.0秒 |
| FLV | H.264/AAC | 通过 | 通过 | 300帧，481280音频样本，5.0秒 |
| WAV | PCM，无视频轨 | 通过 | 通过 | 音频导出格式，不做视频定位 |

FLV额外样本受AAC编码/容器时间信息影响，未将其当作精确音画同步结果。当前只证明依赖/格式可用，不证明产品录制与剪辑功能。
原生探针调用FFmpeg解码器，对四视频各完整解码300帧并定位5秒；swscale交给Qt QImage/QPainter生成PNG，实际查看过一张合成测试图。

### R2播放路径调查：负向结果与选择

| Qt原生后端 | 实际结果 | 证据 |
|---|---|---|
| MP4 | 后台错误；一次提高运行权限的对照仍error_code=1/InvalidMedia、0帧 | qt-mp4.json，qt-mp4-diagnostic.json |
| MOV | 后台错误，0帧 | qt-mov.json |
| AVI | 时长/位置可前进，但20秒内0个可验证视频帧 | qt-avi.json |
| FLV | 后台错误，0帧 | qt-flv.json |

上述四个兼容性检查均未通过，未被包装成绿色功能测试。对照没有证明根因，不能断言所有Windows上的Qt都不支持这些格式。
依原设计选择FFmpeg解码+Qt输出；备选路线的完整解码、5秒定位和Qt图像交接4/4通过。
这不是完整播放器：实际音频输出、连续播放时钟、暂停/倍速/音量/全屏UI、长时音画同步仍由后续Phase 6及相关阶段实现/验收。
Qt原生probe只留作诊断工具，不保留为第二套产品播放后端；不安装全局解码包。

### 红绿验证、复核与回归

| 过程 | 真实结果 | 原始输出 |
|---|---|---|
| 最初探针/样片不存在 | 按预期失败，随后最小实现转绿 | phase1-preflight/red-build-contract.txt |
| 新增原生解码探针 | 缺EXE失败，随后四格式转绿 | phase1/red-native-decode.txt |
| 新增依赖哈希锁 | 缺锁失败，记录后转绿 | phase1/red-dependency-lock.txt |
| 代码复核发现锁未绑定实际选用前缀 | 错目录/篡改输入两个反例先失败，修复后都通过 | phase1/red-selected-dependency.txt，ctest-reviewed.txt |
| 常规构建目录全量CTest | 3/3入口通过：2个GTest、4个主Python方法、2个负向回归方法 | phase1/ctest-reviewed.txt |
| 全新build-phase1-clean目录配置/编译/全量CTest | 构建退出0，CTest 3/3通过 | phase1/clean-configure.txt，clean-build.txt，clean-ctest.txt |
| 故意指定错误Qt前缀 | CMake按预期退出1，拒绝解析到前缀外的Qt5::Core | phase1/reject-unselected-prefix.txt |
| 规范/文档/阶段边界回归 | 15份文档、当前链接、30项需求映射、27份原生哈希通过；T003起未完成且无src/recording | phase1/document-regression.json |
| 原生Spec Kit前置回归 | 退出0、特性及文档发现正常 | phase1/speckit-prerequisites.json |

上表所有相对证据均在work/runs/下。固定副本和样例保留，不删除或覆盖原数据。
S0原始脚本含“不得存在src/测试”的当时边界，仅在Phase 1开工前运行通过，未篡改旧断言或把它当作当前阶段回归。
当前回归由tools/phase1/check_regression.py完成，实际构建复核命令完整记录在docs/build-phase1.md。

### 复核发现与工程决定

一次只读阶段代码复核指出1项Important：旧哈希检查可能验证旧目录而非实际构建输入。
已增加CMake前缀归属检查、按实际FFmpeg/Qt前缀核对哈希，加入错误目录/篡改反例并完成红绿及全量回归。
Minor保留：Python探针程序路径目前固定Release；只承诺并验证串行Release，其他配置未支持，不能用Debug/RelWithDebInfo结果冒充验证。

工程决定及其边界：
1. T001探针依赖T002小工程，允许交叉准备后分别验证；代价是这些探针不能算T006产品编码实现。
2. 全部新工作留用户指定项目目录，在专用分支执行，不另建目录外工作树；main保持原基线，不自动合并。
3. 首次并行MSBuild长时间停在构建系统检查，终止后串行/no-node-reuse可用；根因未证实，仅采用已验证命令，不声称并行构建可用。
4. Qt原生后端负向结果触发已预设的FFmpeg路线；代价是后续必须实现播放器时钟/声音输出并重新验收，不能用图像PNG代替播放通过。
5. 当前串行构建避免运行依赖复制竞争；未承诺并行构建/多配置部署。真实采集、播放UI、恢复、干净系统安装均属后续，不在本阶段凑完成。

### 用户如何验收本阶段

1. 按docs/build-phase1.md在当前环境运行Release构建和CTest，应为3/3入口通过。
2. 查看本节五格式矩阵和work/runs/phase1/中的合成文件/Qt图像；它们只是依赖样例，不是录屏产品演示。
3. 核对Qt原生负向结论、FFmpeg后备路线及剩余未验证项，确认是否接受本阶段技术准备。
只有用户明确确认才更新Phase 1用户阶段验收状态；当前最终统一验收也未通过，不自动进入Phase 2。
