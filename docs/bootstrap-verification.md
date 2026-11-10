# 初始化与阶段验证报告

日期：2026-11-07，Asia/Shanghai。该报告不证明产品功能可用。

说明：原有初始化及各阶段章节记录当时状态；最新结果在文末，不能用S0的“没有src”等历史结论代替当前进度。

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

## Phase 2：T003-T004 阶段验收包（2026-11-07）

### 用户确认与本阶段边界

用户已明确Phase 1验收通过，并接受FFmpeg解码+Qt输出。新阶段仅执行T003/T004，基线733af4d，分支phase-2-foundation。
开工前原Phase 1 CTest 3/3和文档/原生哈希回归均通过，记录在work/runs/phase2/baseline-*。
本阶段完成参数验证、同一对象的线程安全状态模型和独占新建文件接口；无录屏、GUI/CLI产品、编码封装或实际设备访问。
T005及后续任务保持未开始。Phase 2技术验证完成，用户阶段验收仍待明确确认；完整MVP和最终统一验收均未通过。

### 先测试后实现的真实记录

先写tests/unit/options_test.cpp、session_test.cpp、output_file_test.cpp，共18个GTest。
随后仅建立可编译的声明和无行为占位，使测试能因预期行为缺失而失败，不把编译错误算红灯。
红灯实际为18项中14失败、4通过，CTest退出8；原始日志red-foundation.txt及foundation-tests-red.xml保留。
再实现src/recording/options.{h,cpp}、session.{h,cpp}和src/support/output_file.{h,cpp}，没有保留占位实现。
首次完整回归即18/18通过，连同Phase 1旧入口，CTest 4/4通过。其后独立目录构建再次通过。

### 实际检查结果

| 检查 | 实际输入/步骤 | 结果与证据 |
|---|---|---|
| 参数与输出元数据 | 正常配置，非法/非有限数值，零/负/奇数/危险尺寸，容器/扩展名冲突，目标元数据与音源，0/3/5秒之外倒计时，危险Windows路径 | OptionsTest 7/7，不访问真实设备，不创建验证目标 |
| 会话模型 | 合法迁移，乱序/重复拒绝，倒计时取消，错误原因保留，清理确认后才可重启 | SessionTest 6/6；快照与变更受同一mutex保护 |
| 文件保护 | 中文/空格路径，保持打开句柄，既有文件，缺父目录/保留名称/ADS，路径被抢占，并发新建 | OutputFileTest 5/5；NewOnly由系统执行排他新建 |
| 旧文件内容与哈希 | 写入固定合成内容，尝试以同路径创建，再读取原文件 | 内容不变，前后SHA256均为d52a14bdfd25c69d855262435c9a70ec9eec8b43494bb2452fc64a8107bd48b4；old-file-hash.json |
| 并发重复 | 32线程争用同一会话、16线程争用同一输出路径，各重复50轮 | 每轮各一个成功者，100次用例执行通过；concurrency-repeat50.txt |
| 常规构建和完整回归 | work/build-phase2，Release串行；原Phase 1三入口+phase2.foundation | 构建退出0，CTest 4/4；build-green.txt、green-full-ctest.txt |
| 全新独立构建 | work/build-phase2-clean重新配置和编译，运行全部CTest | 构建退出0、CTest 4/4；clean-configure.txt、clean-build.txt、clean-full-ctest.txt；不是干净Windows系统安装验证 |
| 规范与文档回归 | 显式--phase 2检查需求映射、链接、原生哈希与T005起未完成/指定后续文件未出现 | 16份文档、30项需求、27份原生材料哈希通过；document-regression.json |
| 原生Spec Kit | 前置材料发现、只读需求质量清单、扩展钩子检查 | 前置退出0，质量清单12/12；extensions.yml不存在，前后钩子不适用 |

上述相对证据文件位于work/runs/phase2/。每个合成文件目录保留，不递归清理、不修改ACL/权限或全局环境。
Qt/FFmpeg/GoogleTest版本与Phase 1相同，63份依赖输入哈希随全量回归再次核对。
文件创建依据Qt的NewOnly约定，参考[Qt文档](https://doc.qt.io/qt-6/qiodevicebase.html#OpenModeFlag-enum)（该标志自Qt 5.11引入，本机5.15.11已用并发实测）。

### 实际命令与复跑入口

docs/build-phase2.md提供完整配置命令及依赖参数；本阶段真实执行包括：

```powershell
cmake --build work/build-phase2 --config Release --parallel 1 -- /nr:false
ctest --test-dir work/build-phase2 -C Release --output-on-failure
cmake --build work/build-phase2-clean --config Release --parallel 1 -- /nr:false
ctest --test-dir work/build-phase2-clean -C Release --output-on-failure
python -B tools/phase1/check_regression.py --phase 2
python -B .specify/scripts/python/check_prerequisites.py --json --require-spec --require-tasks --include-tasks
```

Python实际为原有专用3.14.7解释器。单独重复并发时在work/runs/phase2工作目录运行foundation_tests.exe，
参数为--gtest_filter=SessionTest.ConcurrentStartsHaveExactlyOneWinner:OutputFileTest.ConcurrentCreatesHaveOneWinnerAndPreserveItsBytes --gtest_repeat=50 --gtest_break_on_failure。

### 复核及边界决定

一次独立上下文只读代码复核未发现Critical、Important或Minor缺陷；复核依据源码、日志/XML及只读旧文件哈希，不冒充独立重跑。
为避免重复台账，阶段状态仍只放PROJECT_WORKFLOW.md；共享文档检查器增加显式阶段参数，保留原默认Phase 1守卫，Phase 2检查不篡改旧历史结论。

范围决定与代价：
1. RecordingSession仅保证同一对象线程安全，不宣称跨进程单实例；后续worker/CLI接入必须另验。
2. completeCleanup是调用者已完成清理的确认，不释放真实设备或编码器；后续必须证明排空/关闭后才调用，不能把当前模型当作真实清理验证。
3. recordingStarted区分真正录制与初始化/倒计时取消，供后续CLI状态映射使用；当前不生成JSON或计时数据。
4. 验证参数不创建文件，实际创建复用QFile并保持NewOnly打开句柄；后续编码不能关闭后用覆盖式路径重开，否则会破坏本阶段保护边界。
5. 测试只通过CTest在项目work内运行并保留合成文件，不改ACL/制造真实磁盘故障；真实权限拒绝、磁盘满、网络文件系统、异步跨会话回调、计时和实际采集均未验证。

本阶段继续只验收本机串行Release；不扩展多配置/并行部署，不合并main、不推送、不初始化OpenSpec。
请按build-phase2.md复跑构建及CTest，并核对18项结果和旧文件哈希；用户明确确认后才标Phase 2阶段验收通过，当前停止，不进入Phase 3。

## Phase 3 最薄录制闭环

用户已明确通过 Phase 2，并授权 T005–T009。开工基线为 `fe1bfc4`。使用项目内专用分支 `phase-3-recording`，基线 CTest 4/4 通过。原始日志、合成输入和输出位于 `work/runs/phase3/`。

| 任务 | 实际结果 | 证据 |
|---|---|---|
| T005–T006 | 测试先因探针不存在退出 1，随后以 FFmpeg 库完成 BGRA→YUV420P→H.264→MP4。独立 ffprobe 和完整解码通过。 | `red-recording.log`、`green-recording.log`、`recording/recording.json` |
| T007–T008 | 测试先因 CLI 不存在退出 1。普通 Windows 权限下通过版本、定时录制、空闲与活动 JSON、两客户端并发、停止落盘、立即重启、中文含空格路径、参数与不覆盖检查。 | `red-cli.log`、`cli/cli.json`、`final-cli-repeat.log` |
| T009 | 测试先因探针不存在退出 1。主显示器 WGC 入口与测试窗口的 D3D11 回读链路已编译。Windows 在 `CreateForWindow` 返回 `0x80070005`，未取得测试帧。保持任务未勾选。 | `red-capture.log`、`wgc-diagnose.log`、`wgc-desktop.log`、`final-ctest.log` |

| 合成输入及设置 | 独立解码与参数核对 | 容器实测码率 |
|---|---|---:|
| 1280×720，15 fps，目标 2000 kbps | H.264，150 帧，10.000 秒，逐帧颜色顺序符合预期 | 16,806 bit/s |
| 1920×1080，30 fps，目标 4000 kbps | H.264，300 帧，10.000 秒，逐帧颜色顺序符合预期 | 56,471 bit/s |

两组输入均是低复杂度纯色切换。码率为实测平均值。两组 BGRA 输入和 MP4 文件的 SHA-256 与实际 FFmpeg 版本记录在 `recording/recording.json`。

### 执行与复核

- MSVC 19.44.35229.0，Windows SDK 10.0.26100.0，Qt 5.15.11，FFmpeg n9.0.2-47-gb204e94e90-20261106。实际构建参数见 [Phase 3 构建入口](build-phase3.md)，版本与配置原始输出见 `environment.txt`、`clean-configure.log`。
- 原生 Spec Kit `check_prerequisites.py --json --require-spec --require-tasks --include-tasks` 退出 0。文档及阶段回归 `check_regression.py --phase 3` 退出 0，覆盖 17 份文档、29 条本地链接、30 项需求映射与 27 个原生文件哈希。
- 全新目录配置和 Release 构建退出 0。最终 `ctest --test-dir work/build-phase3-clean -C Release --output-on-failure` 为 6/7，退出 8，仅 WGC 一项失败。Phase 1 与 Phase 2 回归均通过。最终 CLI 合约执行 `--repeat until-fail:10`，连续 10/10 通过，退出 0。
- CLI 的受限运行曾因命名管道权限失败。普通 Windows 权限的并发测试进一步发现 detached 后台继承了调用方输出句柄，关闭继承后，启动命令正常退出且后台持续写帧。复核后还校验命名管道客户端的登录会话。
- WGC 在受限运行时初始化被拒绝。普通权限下，跨进程和同进程创建纯色窗口均在获取捕获目标时被拒绝。在 Windows 26H2 构建 26300.9711 上，最终探针报告窗口站 `WinSta0`，当前桌面及输入桌面均为 `Default`。已尝试普通可见窗口与等待 DWM 提交。真实主显示器未录制，最低 Windows 版本、DPI、窗口缩放和最小化均未验证。实际采集仍需可用且已授权的合成测试桌面。实现使用 Windows 提供的监视器捕获接口。 [Microsoft CreateForMonitor](https://learn.microsoft.com/en-us/windows/win32/api/windows.graphics.capture.interop/nf-windows-graphics-capture-interop-igraphicscaptureiteminterop-createformonitor)

### 本阶段实现边界

- CLI 的录制模式为静音 H.264/MP4，显式传入输出路径。配置保存、其他格式及音频由各自任务承接。
- 编码使用恒定帧率时间基。后台状态时长使用单调时钟，帧数来自已写入封装器的包。高负载下的长时间帧率稳定性和异步设备故障交付仍未验证。
- 用户可复跑合成样例与 CLI 合约检查。T009 需补齐采集结果后再判断 Phase 3 整体验收。Phase 4 尚未授权。

### T009 补验记录

- 用户确认本地测试页能看到红绿切换与四角标记 01–04。该观察为合成输入检查。
- 执行器以 Win32 前台窗口标题标记和主显示器物理范围做采集前检查。等待 90 秒后结果为 `fixture_not_foreground`，退出 2。随后检查现存可见窗口也没有找到同标题测试页。WGC 全屏命令未启动，未生成 MP4。
- 非采集回归 `ctest --test-dir work/build-phase3-clean -C Release -E '^phase3.wgc_test_window$' --output-on-failure` 退出 0，6/6 通过。
- 证据位于 `work/runs/phase3/t009-20261107-185003-540/capture.log` 和 `work/runs/phase3/t009-followup-regression.log`。T009 技术状态继续待补验。

### T009 单屏全屏实测

- 2026-11-07 18:58:49，主屏前台窗口标题和物理范围均匹配全屏合成页。实际运行 `wpsrecorder_cli.exe --record --duration 6 --output <本次目录>/t009-display.mp4 --res 1280x720 --fps 15 --audio none`。
- `IGraphicsCaptureItemInterop::CreateForMonitor` 返回 `0x80070005`，CLI 退出 1。未取得帧，未创建 MP4，因此无可核对的解码、画面或哈希结果。此前无法开始录制的就绪问题在本轮已排除。 [Microsoft CreateForMonitor](https://learn.microsoft.com/en-us/windows/win32/api/windows.graphics.capture.interop/nf-windows-graphics-capture-interop-igraphicscaptureiteminterop-createformonitor)
- 在相同环境编译独立访问探针。STA、MTA 均找到主显示器，`GraphicsCaptureSession::IsSupported()` 均为真，两次 `CreateForMonitor` 都返回 `0x80070005`、退出 1。探针未启动捕获会话。所查图形捕获策略和同意项未返回已配置值，拒绝的具体来源未确定。 [Windows 图形捕获策略](https://learn.microsoft.com/en-us/windows/client-management/mdm/policy-csp-privacy#letappsaccessgraphicscaptureprogrammatic)
- 全量命令 `ctest --test-dir work/build-phase3-clean -C Release --output-on-failure` 为 6/7，退出 8。唯一失败项 `phase3.wgc_test_window` 在 `CreateForWindow` 返回同一错误。Phase 1、Phase 2、合成 MP4 和 CLI 回归通过。
- 原始证据在 `work/runs/phase3/t009-20261107-185847-231/` 下的 `capture.log`、`access-probe.log` 和 `policy-readonly.log`。全量回归见 `work/runs/phase3/t009-fullscreen-ctest.log`。

### T009 会话与服务预检

- 2026-11-08 只读核对。Windows 26H2 构建 26300.9711。当前会话与活动控制台会话均为 1，客户端协议为 0，连接状态为 0。显卡为 NVIDIA GeForce RTX 4070 Laptop GPU，驱动版本 32.0.15.6624。证据见 `session.log`。
- `CaptureService` 模板和当前会话的服务实例均存在，启动类型均为手动，查询时实例处于停止状态。手动为 Microsoft 所列默认值。仅凭这次状态无法判断拒绝原因。证据见 `capture-service.log`。 [Microsoft OneCore Capture Service](https://learn.microsoft.com/en-us/windows/application-management/per-user-services-in-windows#list-of-per-user-services)
- 重跑原独立探针依然得到 `WGC_IsSupported=1`、`CreateForMonitor=0x80070005` 和退出码 1。以同一源码通过 MSVC 静态运行库重建 x64 便携版，`dumpbin /DEPENDENTS` 只列出 Windows 系统组件。本机执行便携版得到相同结果。探针和日志位于 `work/runs/phase3/t009-readiness-20261108/`。
- [会话预检说明](build-phase3.md#t009-会话预检) 给出普通 PowerShell 和替代机器的检查方法。本轮只做预检，待环境通过后再运行单屏全屏采集和全量回归。

### T009 普通 PowerShell 对照

- 用户手动从 PowerShell 运行同一便携探针。主显示器可识别，`WGC_IsSupported=1`，`CreateForMonitor=0x80070005`，退出 1。用户查看 Windows 截图权限页后报告显示允许。用户提供的结果保存在 `work/runs/phase3/t009-readiness-20261108/user-power-shell.txt`。
- 另以只读方式核对设备侧 `AllowScreenCapture` 和 `LetAppsAccessGraphicsCaptureProgrammatic` 的已知位置，未读到已配置值。本次读取的用户图形捕获同意项为 `NotSpecified`。检查的两个事件通道在本机未找到，最近 30 分钟的所查服务控制管理器错误事件中也无 `CaptureService` 匹配项。原始结果见同目录 `effective-screen-capture-policy.log` 和 `capture-events-console.log`。 [Microsoft 屏幕捕获策略](https://learn.microsoft.com/en-us/windows/client-management/mdm/policy-csp-experience#allowscreencapture)
- 普通 PowerShell 与执行器均复现，截图权限页显示允许仍未能确认拒绝来源。当前环境预检失败，待另一台有权测试的 Windows 机器通过同一探针后，再采集合成主屏及运行全量回归。

### T009 本机选择器对照

- 在项目忽略目录 `work/runs/phase3/t009-picker-20261108/` 构建独立 x64 探针。使用拥有者 HWND 初始化 Windows `GraphicsCapturePicker`。探针没有启动捕获会话的代码。 [Microsoft 桌面应用选择器说明](https://learn.microsoft.com/en-us/windows/apps/develop/ui/display-ui-objects)
- 第一版从执行器运行时完成初始化，随即返回空目标，探针报告 `picker_result=canceled`、退出 3。单凭该结果无法区分对话框未显示、系统未提供目标或用户取消。证据见 `picker-interactive.log`。
- 增加手动确认后重建。手动版 `--check` 输出 `picker_initialized=1 session_started=0`，退出 0。证据见 `manual-build.log` 和 `manual-self-check.log`。等待用户在普通 PowerShell 完成选择器交互。未启动屏幕采集。
- 同轮程序式探针仍在 `CreateForMonitor` 返回 `0x80070005`，退出 1。对照结果见 `direct-comparison.log`。

### T009 系统选择器与 GUI 进程对照

- OneCore Capture Service 处于运行状态时，独立探针仍在 `CreateForMonitor` 返回 `0x80070005`、退出 1。服务未启动无法解释这次拒绝。证据见 `service-before.log` 和 `direct-before.log`。
- 用同一访问探针源码构建 Windows GUI 子系统版本，先成功创建隐藏的自有 HWND，再调用 `CreateForMonitor`，同样返回 `0x80070005`、退出 1。证据见 `gui-probe/access.log`。
- 通过探针自己的启动确认打开系统选择器，控件树确认出现“捕获 T009 WGC Picker Probe”，列表包含项目自己的测试窗口。系统选择器没有收到用户的 Windows 捕获确认，探针报告 `picker_result=timeout_or_closed`、退出 3。未获得目标，未启动捕获会话。证据见 `picker.log`。 [Microsoft GraphicsCapturePicker](https://learn.microsoft.com/en-us/windows/uwp/api/windows.graphics.capture.graphicscapturepicker.picksingleitemasync?view=winrt-22000)
- 全量 CTest 6/7，退出 8。唯一失败项为 `phase3.wgc_test_window`，在 `CreateForWindow` 返回 `0x80070005`。证据见 `ctest.log`。本轮日志均在 `work/runs/phase3/t009-self-20261108/`。T009 技术状态仍未通过。

### T009 选择器授权确认

- 2026-11-09 打开 Windows 选择器，用户选择项目自有测试窗口并确认。探针返回 `picker_result=allowed width=426 height=173 session_started=0`，退出 0。目标获取已验证，本次没有启动捕获会话。
- 随后独立程序式预检仍在 `CreateForMonitor` 返回 `0x80070005`、退出 1。需分别验证已授权合成窗口的采集与正式 CLI 的主屏路径。原始日志见 `work/runs/phase3/t009-picker-confirm-20261109-220414/`。

### T009 选择器合成窗口采集探针

- 现有探针在新增 `--picker` 输入时先退出 2。随后把已授权目标接入原有 WGC 会话、D3D11 读回与 MP4 编码链路。测试限定窗口名和 320×240 尺寸，并在编码前逐像素检查合成红绿画面。
- Release 构建通过。初次直接弹出选择器返回空目标，增加显式启动确认后通过控件树确认系统选择器已显示。该轮交互在 110 秒内没有完成，测试退出 1，无 MP4 验证结果。
- 非采集回归 6/6 通过。全量 CTest 6/7，退出 8，唯一失败项仍为直接创建合成窗口 WGC 目标返回 `0x80070005`。构建、尝试及回归日志见 `work/runs/phase3/t009-picker-media/`。

### T009 选择器授权全屏实录

- `--picker-display` 在前版探针退出 2 后实现。Release 构建通过，独立四角检查接受 FFmpeg 合成样例并拒绝缺角样例。初轮全屏选择得到窗口目标，随后窗口复测选择得到 1920×1080 目标，二者均在采集前因目标不匹配退出。
- 用户从系统选择器选择单个 1920×1080 主显示器。探针确认全屏合成窗口的前台与边界，并逐帧检查原始画面的红绿底色和四角。WGC → D3D11 → 原有 MP4 编码链路成功。ffprobe 确认 H.264、1280×720、15 fps、6 秒、90 帧。独立完整解码得到红色 45 帧、绿色 45 帧，每帧四角通过。样例、SHA-256、解码及选择日志位于 `work/runs/phase3/t009-picker-display/`。
- 同轮 `CreateForMonitor` 仍返回 `0x80070005`。全量 CTest 为 6/7，退出 8，唯一失败项为程序式 WGC 窗口捕获，同样返回 `0x80070005`。记录见 `direct-after-picker.log` 与 `final-regression.log`。正式 CLI 的主屏录制及 R3 完整兼容性仍未验证。

### T009 应用级授权诊断

- 独立 Win32 进程中，`GetCurrentPackageFullName` 返回 15700（无包身份），查询 `graphicsCaptureProgrammatic` 的 `CheckAccess` 返回 `0x80070005`，`CreateForMonitor` 也返回 `0x80070005`。这里只查询权限与尝试创建捕获目标，未请求系统授权或启动捕获。证据见 `work/runs/phase3/t009-capability/check-access.log`。
- Microsoft 的 `TryCreateFromDisplayId` 路线要求包清单声明 `graphicsCaptureProgrammatic`，并先执行程序式授权请求。该要求针对该 WinRT 路线，上述探针不足以判定本机经典 Win32 `CreateForMonitor` 被拒的原因。 [Microsoft TryCreateFromDisplayId](https://learn.microsoft.com/en-us/uwp/api/windows.graphics.capture.graphicscaptureitem.trycreatefromdisplayid)
- 已构建同进程对照探针，静默自检退出 0。探针将在同一进程内比较选择器确认前后的 `CreateForMonitor`，仅创建捕获目标。人工确认结果待记录，探针及构建证据位于 `work/runs/phase3/t009-same-process/`。

### T009 正式 CLI 选择器授权

- 同进程对照选择了 1920×1080 主屏，选择器返回有效目标。确认前后的 `CreateForMonitor` 均为 `0x80070005`，没有启动采集。证据见 `work/runs/phase3/t009-same-process/interactive-comparison.log`。
- 用户确认用正式 CLI 通过 Windows 选择器授权验收。在既有 `--record` 增加显式 `--pick-display`，沿用同一录制会话和编码器。原参数调用和后台动作继续走程序式路径。
- 新参数测试先复现未知选项，Release 构建及 CLI 契约测试通过。全量 CTest 6/7，程序式窗口采集项仍返回 `0x80070005`。正式 CLI 的合成全屏录制结果见下一节。构建与回归证据见 `work/runs/phase3/t009-cli-picker/`。

### T009 正式 CLI 实录与本机技术验收

- 用户在清理后的单屏上选择整个主显示器。实录命令为 `wpsrecorder_cli.exe --record --pick-display --duration 6 --output <测试目录>/capture.mp4 --res 1280x720 --fps 15 --audio none`，退出 0。
- ffprobe 核对 H.264、1280×720、15 fps、6.000 秒、90 帧。独立完整解码得到红色和绿色各 45 帧，全部四角标记通过。产物 SHA-256 为 `52ab3e5103215fc504f5eff60db53de3afc330b7bf26f325d59914821f9f2e70`。
- 录制后全量 CTest 6/7，退出 8。唯一失败仍是程序式 WGC 窗口项的 `0x80070005`。排除该环境限制项后，核心回归 6/6，退出 0。按用户确认的本机正式 CLI 选择器口径，实际录制和核心回归已完成。其他 Windows 版本和 DPI 的 R3 兼容性尚未验证。
- 样例及原始证据位于 `work/runs/phase3/t009-cli-picker/`，包括 `capture.mp4`、`capture.json`、`ffprobe-cli-display.json`、`cli-display.log` 及两份录制后回归日志。用户明确确认 T009 按选择器授权口径验收通过。确认后重新核对样片 SHA-256 并独立解码，90 帧的红绿与四角检查结果一致。项目停在 Phase 3。

## Phase 4 音频时间线与共用会话

- 2026-11-10 从 `a0f0766` 开始 T010–T013，沿用 Phase 3 的 MSVC、Qt 5.15.11 和 FFmpeg 构建。先跑新增用例，时间线缺少 `durationNs`、CLI 拒绝麦克风模式、GUI 可执行文件缺失，分别记录在 `timeline-red.log`、`audio-red.log` 和 `gui-red.log`。随后运行 `cmake --build work/build-phase3-clean --config Release --parallel 1 -- /nr:false`，构建通过。
- 合成测试覆盖无音轨、麦克风、系统声音、混音、静音及模拟设备失败。代表样片 `audio/mix.mp4` 完整解码得到 150 帧、10.000 秒。3 秒暂停未进入成品，440 Hz 和 660 Hz 两路信号在第 0、5、9 秒与画面闪光对应。样片 SHA-256 见 `audio/audio.json`。
- 离屏测试用正式 GUI 代码验证启动、暂停、继续和停止。关闭时选择继续录制及强制结束 GUI 后，CLI 均能看到帧数增长并停止录制，输出可解码。结果见 `gui/gui.json`。
- 按 [复跑命令](build-phase4.md) 执行，Phase 4 专项 2/2 通过。全量 CTest 8/9，退出 8。唯一失败项 `phase3.wgc_test_window` 在本机程序式捕获时返回 `0x80070005`。原始证据均在 `work/runs/phase4/`。
- 真实麦克风、系统回环和长时间同步未实测。Phase 4 技术验证完成，待用户验收。

### Phase 4 十分钟音画与 WGC 复测

- 2026-11-10，使用 `0c29db4` 的 Release 产物，在 Windows 26H2 26300.9711 本地登录会话复测。证据在 `work/runs/phase4/followup-20261110-104448/`。
- 执行 `cli_test_driver.exe --record --duration 600 --audio mix --output <证据目录>/synthetic-600s.mp4 --res 320x240 --fps 15`，退出 0。期间用同一驱动暂停 3 秒后继续，暂停前后两次状态均为 186.8308444 秒、2803 帧。受限执行环境拒绝创建命名管道，以上结果来自经审批的本地执行。
- ffprobe 和 FFmpeg 完整解码得到视频 9000 帧、音频和容器各 600.000 秒。第 0、300、599 秒的 440 Hz 和 660 Hz 起始与闪光落在同一 10 ms 测量格。测量脚本先确认会拒绝旧 10 秒样片。数据、复核脚本与哈希在 `sync.json`、`check_sync.py`。本轮证据覆盖合成源时间线，真实设备时钟漂移待实测。
- 普通 Windows 登录会话中，独立 STA 探针确认支持 WGC，`CreateForMonitor` 仍返回 `0x80070005`，未开启捕获会话。项目自带纯色窗口的 `CreateForWindow` 同样被拒。见 `direct-monitor.log`、`direct-window.log`。T009 已验收的 Windows 选择器路径仍是本机已验证的交互录制入口。 [Microsoft 屏幕捕获](https://learn.microsoft.com/en-us/windows/uwp/audio-video-camera/screen-capture)
- 复跑 `ctest --test-dir work/build-phase3-clean -C Release --output-on-failure`，8/9 通过，退出 8。唯一失败为程序式 WGC 窗口项，原始结果见 `ctest.log`。

### Phase 4 真实音频设备短测

- 2026-11-10，用户确认环境就绪后，在本机运行 `endpoint_probe.exe system <证据目录>/tone-660.wav` 和 `endpoint_probe.exe mic`。探针链接 Release 生产 WASAPI 采集与重采样模块，分别测试默认播放端点的回环和默认麦克风。只保存统计值。 [Microsoft WASAPI 回环](https://learn.microsoft.com/en-us/windows/win32/coreaudio/loopback-recording)
- 系统回环播放 3 秒 660 Hz 测试音，读回 301 个音频包、144480 个重采样后的样本帧，660 Hz 幅度 0.0958807，退出 0。见 `system-endpoint.log`。
- 麦克风初测信号很弱，峰值 0.000666411。提示用户在麦克风附近发声后，三个短窗均取得约 19.5 万个样本帧，峰值分别为 0.170467、0.241836、0.218278，均退出 0。见 `mic-endpoint.log` 和 `mic-stimulus.log`。
- 两个真实音频端点的短时采集均通过。证据与探针源码在 `work/runs/phase4/followup-20261110-104448/`。真实双路混音和实际录屏的长时间同步待实测。

## Phase 5 范围截图与设置

- 2026-11-10，从 `ec4c2ab` 开始 T014–T016，Phase 4 已获用户确认验收。Windows 26H2 26300.9711、MSVC 19.44、Qt 5.15.11、CMake 3.28.1，FFmpeg 沿用项目依赖锁。先编译新增坐标、截图和设置测试，因功能头文件缺失而失败，见 `work/runs/phase5/red.log`。实现后 `cmake --build work/build-phase3-clean --config Release --parallel 1 -- /nr:false` 退出 0，见 `build-verified.log`。
- AC-05 实录只采集用户从系统选择器确认的项目纯色窗口。首轮目标校验不符，未开启采集。第二轮用正式 CLI 的 `--record --pick-target --window <HWND> --duration 60 --res 320x240 --fps 15 --audio none --output <样片>`。脚本移动并缩放窗口，输出维持 320×240，按比例加黑边。最小化期间固定在 20 帧、1.334 秒；恢复并继续后到 28 帧，关闭目标时退出 0。FFmpeg 完整解码 28 帧，红色 13 帧、绿色 15 帧。命令入口为 `tests/integration/test_window_scope.py`，证据在 `work/runs/phase5/window-110737/`。
- AC-05/07 的合成端到端选区为 `36,8,20,16`，得到 8 帧 40×32 MP4 和两张 20×16 PNG，均解码为预期绿色。录制中和空闲截图内容正确，同名 PNG 拒绝写入且 SHA-256 不变，越界区域无输出。证据在 `work/runs/phase5/scope/`。DPI 换算和光标标记随裁切、画布适配的坐标断言通过。设置测试写入并重新读取 INI，独立查看文件确认 1280×720、24 FPS、系统音源、5 秒倒计时及输出目录。
- `ctest --test-dir work/build-phase3-clean -C Release --output-on-failure` 共 10 项，9 项通过，基础目标 23 个用例通过。退出 8 的唯一失败为原程序式 WGC 窗口项，本机继续返回 `0x80070005`。原始输出见 `work/runs/phase5/ctest.log`。选择器路径使用 Windows 授权，窗口改尺寸时重建 WGC 帧池。 [Microsoft WGC 尺寸变化处理](https://learn.microsoft.com/en-us/windows/uwp/audio-video-camera/screen-capture)
- 独立审查发现选择器元数据可能把同名同尺寸的窗口或同尺寸显示器误判为同一目标。用两个纯色窗口复现，修复前进入授权等待，测试 4 秒超时。修复后明确拒绝，未生成截图，复测脚本退出 0。证据见 `duplicate-red.log`、`duplicate-green.log`，再次构建见 `build-final-review.log`。显示器同尺寸的拒绝分支未在双屏实测。
- 本轮使用真实窗口实录和合成选区，未在真实高 DPI 桌面逐像素复核框选和光标，也未手工复测 GUI 重启。Phase 5 技术交验待用户确认。

## Phase 6 五格式播放与剪辑

- 2026-11-10，从 `3be64f5` 开始 T017–T021。用户明确验收 Phase 5。沿用 Windows、MSVC 19.44、Qt 5.15.11、CMake 3.28.1 和项目 FFmpeg 依赖锁。先跑格式测试，旧版拒绝 MOV。剪辑区间和播放器驱动先因实现头文件缺失而失败。证据为 `formats-red.log`、`editing-red.log`、`player-red.log`。
- 执行 `cmake --build work/build-phase3-clean --config Release --parallel 1 -- /nr:false`，Release 构建退出 0，见 `build-reviewed.log`。录制与导出共用编解码配置。MP4、MOV、FLV 为 H.264/AAC，AVI 为 MPEG-4 Part 2/PCM，WAV 只含 PCM 音轨。四种录制、五种导出均经 ffprobe 核对并由 FFmpeg 完整解码。无音轨 WAV 被拒绝且无输出。清单、样片和哈希见 `work/runs/formats/formats.json`。
- 离屏驱动用真实播放器类打开四种录制视频。定位 0.25 秒后均为预期红色，暂停计时冻结，0.5×、1×、2×按顺序加速，音量和全屏切换通过。首次可显示图像但音频输出为零，定位到运行目录漏带 Qt 音频插件。补齐并记录哈希后，四格式均向本机音频输出写入 PCM，末尾 0.2 秒的设备处理计数均为 200000 微秒。结果见 `playback.json`。离屏 GUI 另存区间 [0.2,0.8) 得到 9 帧，原文件哈希未变。
- 剪辑用已知颜色序列和测试音。裁剪 [2,8) 得到 60 帧，拆分 [0,5) 和 [5,10) 各 50 帧，逆序拼回后拼接不同尺寸、帧率且无音轨的素材，共 120 帧，尾段为静音。所有视频从零计时，颜色顺序与输入标记相符，源文件哈希不变。越界、无输出帧的区间和同名目标被拒绝。证据见 `editing/editing.json`。
- 独立审查补测了三处边界。AVI 在 83.333 FPS 原报 MPEG-4 时间基超限，限定该编码器的有理数上限后完整解码通过。过短中间片段原来成功但丢画面，现在在创建文件前拒绝。44.1 kHz 转 48 kHz 的 0.25 秒 WAV 末尾原填零，排空重采样缓冲后 12000 个样本完整且末尾仍有原信号。手动暂停或定位会丢弃旧音频缓冲，正常播放到末尾会等待已送入设备的 PCM。相关失败证据见 `fractional-red.log`、`short-edit-red.log`、`resample-red.log` 与 `audio-output-red.log`。 [FFmpeg 编解码缓冲说明](https://ffmpeg.org/doxygen/trunk/avcodec_8h_source.html)
- 全量回归复跑曾在 10 秒暂停用例偶发写出第 151 帧。定时写帧前加入截止边界检查后，旧用例精确通过 10.000 秒与 150 帧。最后执行 `ctest --test-dir work/build-phase3-clean -C Release --output-on-failure`，Phase 6 专项 3/3、全量 12/13，退出 8 的唯一失败仍是本机程序式 WGC `0x80070005`。证据为 `ctest-verified.log`、`build-timed.log`、`ctest-release.log`。中文和空格路径另存通过，完整解码 9 帧，源哈希不变，见 `unicode.log`。
- 所有媒体是合成素材。本轮验证正常收尾、参数拒绝与源文件保护。逐格式强制中断恢复属于 T023，未实测。倍速会随采样速度改变音调。Phase 6 用户验收待确认。

## Phase 7 异常稳定性与基础交付

- 2026-11-10，从 `4295cf5` 开始 T022–T027，用户已明确验收 Phase 6。沿用 Windows 26H2 26300.9711、MSVC 19.44、Qt 5.15.11、CMake 3.28.1 及项目 FFmpeg 锁定版本。先跑失败用例，旧版在封装完成前暴露成品名。随后写入同目录独占 `.part`，正常收尾后无覆盖发布。先跑安装命令时也复现缺少安装树。见 `failures-red.log`、`install-red.log`。
- 设备占用、设备丢失、受控 AVIO 写失败、只读同名和路径冲突均返回非零。启动竞争只允许一个后台。迟到的同名文件保持原样，受控失败的已收尾部分文件可解码。GUI 客户端被终止后 CLI 可接管，后台自行失败时 GUI 显示部分文件位置。状态请求的受控超时为 10.13 秒，停止命令仍可收尾。255 个 UTF-16 单元文件名通过。证据见 `failures/failures.json`、`work/runs/phase4/gui/gui.json`。实机设备占用与磁盘真实写满用故障注入代表。
- 强制中断四种格式后，成品名均未出现，原 `.part` 被保留，CLI 回到空闲并能录制新文件。对本轮 AVI 和 FLV 重封装分别救出 18 帧和 13 帧视频。MP4、MOV 缺少正常收尾信息，本轮用 FFmpeg 直接重封装未恢复。操作见 [恢复说明](build-phase7.md#恢复录制或导出的部分文件)。
- `test_soak.py` 用独立测试会话录制 1080p30 合成双音和三色画面。墙钟 601.259 秒，视频 600.000 秒、18000 帧，音频完整解码。最长同色 5 帧，118 次状态采样持续推进，最大间隔 5.292 秒。工作集首尾从 64.07 增至 67.55 MiB，峰值 67.82 MiB。按整机容量归一的累计 CPU 采样峰值为 0.96%。未测得需要增加队列的瓶颈。最终版 20 次启停均回到空闲，1–5 帧成品均可解码。见 `soak/soak.json`、`cycles-release/cycles.json`。长测输入为缩放到 1080p 的合成画面，真实高负载桌面未长测。
- `cmake --install work/build-phase3-clean --config Release --component Runtime --prefix <项目内新目录>` 生成 `bin/`。ZIP 含 `exe_cli/` 两个正式 EXE、Qt/FFmpeg、VC 运行库、许可和样片，共 45 条目，CRC 和内容哈希通过。已存在的空安装路径在复核版被拒。重新解压后仅以 Windows 系统 PATH 启动正式 GUI、查询 CLI 版本与状态，配套驱动使用同一套部署依赖完成四格式合成录制、内置播放及 9 帧 GUI 裁剪。证据见 `install-release.log`、`delivery-release.log`、`package-release/package-smoke.json`。未在独立干净 Windows 复跑。 [CMake 运行库安装](https://cmake.org/cmake/help/latest/module/InstallRequiredSystemLibraries.html)
- 用户通过 Windows 选择器确认项目纯色窗口，正式 CLI 实录 6.000 秒，完整解码 90 帧，红 46 帧、绿 44 帧。样片、哈希和许可随 `work/delivery/wpsrecorder-basic-0.0.1-win-x64.zip` 放置，实录证据在 `sample-121427/`。
- Release 最终构建退出 0。执行 `ctest --test-dir work/build-phase3-clean -C Release --output-on-failure`，全量 13/14，唯一失败仍是本机程序式 WGC `0x80070005`。见 `build-release.log` 和 `ctest-release.log`。Phase 7 用户验收待确认。
