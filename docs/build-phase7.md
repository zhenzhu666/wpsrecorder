# Phase 7 运行、恢复与验证

从项目根目录沿用 [构建环境](build-phase3.md)，按 [安装与分发](packaging.md) 生成独立运行目录和 ZIP。正式包的 `exe_cli/` 下同时放置 GUI 与 CLI，两者共用同一套运行库。

```powershell
cmake --build work/build-phase3-clean --config Release --parallel 1 -- /nr:false
ctest --test-dir work/build-phase3-clean -C Release -R '^phase7\.' --output-on-failure
ctest --test-dir work/build-phase3-clean -C Release --output-on-failure
```

## 恢复录制或导出的部分文件

- 成功收尾后才显示成品文件名。录制中与失败后可见 `原文件名.扩展名.part`。接近 Windows 文件名上限时，部分文件使用稳定的短名，界面或错误输出会给出路径。
- 先确认 CLI 已报告空闲。保留原始 `.part`，使用副本尝试恢复。若程序已完成收尾但目标名冲突，副本可改用正确扩展名并打开。
- 强制中断可能没有完成容器索引。已验证可从本轮 AVI、FLV 的副本救出视频帧，例如下面的命令。输出路径需全新。MP4、MOV 在本轮硬中断下没有可直接重封装的视频流，保留原文件供后续分析。

```powershell
ffmpeg -v error -i '.\clip.avi.part' -map 0:v:0 -c copy '.\recovered.mkv'
```

长录制和反复启停复跑使用 `tests/integration/test_soak.py`，按 [稳定性验收步骤](../tests/acceptance/soak.md) 操作。原始证据在 `work/runs/phase7/`，本地 ZIP 在 `work/delivery/`。验证结果见 [阶段报告](bootstrap-verification.md#phase-7-异常稳定性与基础交付)。
