# CLI 契约

对外文件名为 wpsrecorder_cli.exe，评测运行目录为 bin/，ZIP 中为 exe_cli/。
Phase 6 支持 MP4、MOV、AVI、FLV 视频录制，以及范围选择和 PNG 截图。WAV 通过 GUI 纯音频导出。
本地构建见 [项目 README](../../../README.md)，实际主屏录制复核见 [基础版使用与验收](../../../docs/build-phase8.md)。下列命令为最终评测目录的示例。

## 命令

```powershell
.\bin\wpsrecorder_cli.exe --version
.\bin\wpsrecorder_cli.exe --record --duration 10 --output .\work\runs\timed.mp4 --res 1920x1080 --fps 30 --audio none
.\bin\wpsrecorder_cli.exe --start --output .\work\runs\background.mp4
.\bin\wpsrecorder_cli.exe --status
.\bin\wpsrecorder_cli.exe --stop
```

- --version：一行版本号，成功0，不启动录制后台。
- --record --duration N：N为有限正秒数，等待完整录制和收尾，再成功0；错误非0。
- --record --pick-display：显式选择 Windows 交互授权，适用于本机拒绝程序式主屏捕获时的定时录制。须在系统选择器中选择整个主屏，取消或超时非0。录制时长从授权完成且开始录制后计。
- --start：启动/连接本用户当前登录会话的唯一录制后台，收到开始成功确认后返回0；重复开始非0。
- --stop：停止同一后台并等待落盘；空闲停止非0并说明“没有正在录制的会话”。不杀进程代替正常收尾。
- --status：一行规定JSON；无后台也成功0、state=idle；不能混入日志/横幅。
- 一次调用只能有一个动作；冲突动作、非法参数非0。错误文字到stderr，不污染status stdout。

## 参数与默认值

--output 为文件路径，接受绝对路径或相对调用者工作目录的路径；后台启动前转换为绝对路径。
未提供则使用已保存输出目录并生成唯一文件名；目录尚未配置时明确提示设置或传 --output，不猜测写入位置。
开发和自动测试禁止写到项目外。指定父目录不存在时明确错误，不静默创建任意目录。
--res 默认1920x1080，--fps 默认30，--bitrate 单位kbps、未提供按画质档位。
--audio 为 none/mic/system/mix，默认 none。非法值拒绝。选用设备失败时报告错误，正常静音写入静音音轨。
--countdown 为 0、3 或 5 秒，默认 0，适用于 --record 和 --start。倒计时不计入成品时长。
四种视频输出由扩展名选择；WAV通过GUI导出音频，不新增课程未要求的CLI子命令。
--duration 只影响 --record，不将其误用于 --start；--record 缺失duration报错。
--window HWND 或 --region x,y,width,height 可选其一，适用于录制和截图。区域使用主屏左上角为原点的物理像素。窗口句柄接受十进制或带 0x 的十六进制。
--pick-target 与 --pick-display 互为别名，用于定时录制或空闲截图。选择器应确认指定窗口或主屏。未指定时走程序式创建目标。
--snapshot --output file.png 保存一张空闲截图，接受同样的范围参数。同名输出拒绝覆盖。录制中截图由 GUI 调用现有录制后台。
查询/停止/版本允许解析通用参数但不因它们启动新录制；输出等录制参数对此类动作不生效。

## 状态 JSON

示例为契约示意，不是实际采样结果：

```json
{"state":"recording","duration_sec":12,"frames_written":360,"avg_fps":30.0,"mem_mb":512,"cpu_pct":18}
```

字段要求：state为idle/recording；其余均为有限非负数，frames_written为整数。
duration_sec 为有效时长；avg_fps=实际写入帧数/有效时长，零时长为0。
mem_mb 和 cpu_pct 来自后台录制进程，不是短命CLI；CPU按整机容量0..100%归一。
暂停仍为recording，但有效时长和帧数不增长；不扩展评测必须理解的状态枚举。
无后台时输出全部数值0的idle JSON；已存在空闲后台时可报告其真实资源指标。
读取后台失败与“无后台”须区分：确认为不存在可idle，通信损坏/超时必须非0，不伪造正常状态。

## 本机控制与失败约束

限制当前用户、当前登录会话；禁止网络服务、管理员权限或Windows服务安装作为前提。
控制通道传小型命令、截图输出路径和状态，不传原始帧。开始/停止有有限等待和可解释超时；具体超时由探针测量确定。
后台关闭后不遗留伪活动锁；启动竞争用会话级单实例保护，不依赖可重复监听的管道名。
已存在文件拒绝覆盖。录制写入同目录部分文件，成功收尾后才发布成品名。编码、设备或收尾失败返回非 0，保留可检查的部分文件并在错误中提示路径。

## 生命周期

客户端断连不等于停止：--start 客户端结束后继续后台录制，新 CLI 可查询/停止。
GUI 正常关闭且录制未结束时提供“停止并退出/继续后台/取消”；默认取消，不默默结束或隐藏录制。
GUI 异常退出不杀录制进程；重新打开 GUI 或 CLI 可接管，必须验证可查询/停止。
正常停止、初始化失败或不可恢复错误清理资源，回应后退出录制工作进程，释放单实例占用。
遇到残留标记先检查真实进程及通信，不直接删除活动锁或杀掉未知进程。
注销/系统终止只做有界尽力收尾；不能将进程隔离描述为断电不丢数据。
