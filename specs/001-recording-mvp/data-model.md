# 数据模型与状态约束

产品行为参照spec.md，接口格式参照contracts/cli.md。Phase 2已实现下述配置检查、线程安全状态模型和独占新建文件接口；其余媒体/编辑/语音实体仍是后续设计，不代表已实现。

## RecordingOptions

- target：display/window/region；保存目标标识和像素坐标范围。
- output：绝对路径；文件已存在拒绝覆盖，父目录必须可写。
- resolution：正整数宽高；编码器不接受的尺寸必须明确拒绝或按已显示的规则调整，不静默改参数。
- fps、bitrate：有限正数；fps CLI 默认30，分辨率默认1920x1080，未指定码率按画质档位。
- audio：none/mic/system/mix，默认none；设备选择记录实际设备，不保证下一次仍存在。
- countdown：0/3/5秒；duration：有限正秒数，只有定时录制必须提供。
- container：mp4/mov/avi/flv；wav是有音轨素材的音频导出格式，不作为屏幕录制容器。

接口位于src/recording/options.h：validateOptions(const RecordingOptions&)返回空QString表示有效，否则返回可读原因；
验证不创建文件、不访问屏幕/设备。输出像素采用正偶数宽高，RGBA图像缓冲所需字节不得超出int可表达范围，避免分配尺寸溢出。
窗口ID非零/区域尺寸有效只证明元数据存在，不证明真实目标可采集；编码器实际限制及设备有效性由后续集成验证。

文件接口位于src/support/output_file.h：validateOutputPath只检查元数据，createOutputFile(path,error)以NewOnly原子新建并返回保持打开的QFile。
拒绝已有文件/目录、危险Windows名称、ADS、设备命名空间、相对路径与缺失父目录，不创建父目录，不覆盖旧目标。
元数据可写检查不是实际写权限保证，最终以独占open结果为准；未来编码调用者必须使用返回句柄，不能关闭后按路径覆盖式重开。
write/flush失败由QFile返回，调用者必须处理；本阶段不实现编码器、临时文件发布或恢复流程。

## RecordingSession

内部状态：Idle → Countdown/Starting → Recording ↔ Paused → Stopping → Idle；失败记录 Error 后清理到 Idle。
倒计时取消不产生成功成品。并发开始被拒绝；停止须等待编码器排空和文件关闭。
最小化窗口采用暂停策略，关闭目标安全收尾；设备失效时明确错误，不悄悄切音源。
effectiveTime 排除倒计时和暂停；每路采集时间映射到同一单调时钟。
framesWritten 是实际写入成品的视频帧；队列有上限，丢帧/重采样诊断另记，不用虚构帧数。
Error 包含类别和用户可读原因，不包含凭据或真实内容。

对外state仅idle/recording：Recording/Paused为recording，Stopping按是否已进入过Recording区分；Starting/Countdown为idle，
--start 在 Starting 完成前不返回成功。初始化失败的命令必须非零返回，不能用 idle 掩盖失败。
metrics 为后台录制进程的数值快照；cpu_pct 按整机逻辑处理器总容量归一为0..100%，内存为进程工作集MB。
无后台时 idle 指标为0，详见 CLI 契约。暂停时有效时长与平均帧率分母不增长。

Phase 2接口为RecordingSession：requestStart(0/3/5)、countdownElapsed、markRecording、pause、resume、requestStop、fail、completeCleanup和snapshot。
它只执行合法状态迁移；没有倒计时等待、录屏、暂停时钟、指标采样、JSON或跨进程单实例。
同一对象的读写统一加锁，并发requestStart只有一个成功。snapshot复制state/lastError/recordingStarted。
requestStop包括倒计时/初始化中的取消，先进入Stopping；completeCleanup仅在Stopping/Error可用，是调用者确认真实清理完毕，而非模型自行清理设备。
错误原因保留至下一次成功接受开始请求。recordingStarted只在markRecording后置真，清理后置假。
对外状态映射须据此区分：启动前取消的Stopping仍为idle；真正进入过Recording的Stopping为recording。Phase 3 CLI 通过同一会话对象和后台工作进程报告状态，已验证的 JSON 路径见阶段报告。

## MediaAsset

path、container、video/audio stream metadata、duration、source provenance/hash、completion。
completion 为 partial/final/failed；只有收尾及检查成功才允许 final。
中间文件不伪装成功成品；源文件与导出目标不能指向同一文件。

## EditProject

有序 clips，每项 source/start/end，使用源媒体时间，满足 0 <= start < end <= sourceDuration。
导出重新建立从零起的连续时间线；不同分辨率/帧率/音轨先规范化，缺音轨片段按明确规则填静音。
仅保留实现裁剪/拆分/合并和字幕/旁白所需的最小 JSON，不建通用专业剪辑工程格式。

## SubtitleCue

id、start、end、text；0 <= start < end，文本非空且采用 UTF-8。
保存/导出前检查顺序、越界和重叠；重叠先提示用户修正，不默默丢句或改时间。
播放器与烧录读取同一组 cue；展示时刻采用成品媒体时间，不采用墙钟。

## NarrationTrack / ModelResource

旁白：script、voiceId、speed、volume、start、generatedAudio；speed 有限且>0，volume在UI显示的有效范围内。
模型至少提供两个可选音色以证明音色可调；不做声音克隆。超出视频长度提示修改，不静默截断。
资源：用途、模型ID、版本、来源、SHA256、许可资料和本地路径；模型不入源码Git。
缺失/校验失败给可行动错误；禁止隐式上传内容或自动切云端。
