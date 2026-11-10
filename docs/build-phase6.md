# Phase 6 运行与验证

沿用 [Phase 3 构建环境](build-phase3.md)。在项目根目录运行。

```powershell
cmake --build work/build-phase3-clean --config Release --parallel 1 -- /nr:false
ctest --test-dir work/build-phase3-clean -C Release -R '^phase6\.' --output-on-failure
ctest --test-dir work/build-phase3-clean -C Release --output-on-failure
```

打开 `work/build-phase3-clean/Release/wpsrecorder.exe`。录制输出可选择 MP4、MOV、AVI 或 FLV。留空文件名时，已设默认目录可自动生成 MP4 文件名。

空闲时点击 **Playback and editing**，打开一个已录视频。播放器支持播放、暂停、进度拖动、音量、0.5×／1×／2× 和全屏，按 Esc 退出全屏。倍速会随采样速度改变音调。音频用 FFmpeg 解码后交给 Qt 的默认输出设备。

在剪辑区设置起点和终点，**Export interval** 另存该区间。填入区间内部的 **Split at**，用 **Split into two files** 保存两段。合并时依次打开素材、选择区间并加入列表，使用上下移动按钮调整顺序，再导出。四种视频格式均可另存，选择 WAV 可导出纯音频。无音轨的素材导出 WAV 时会提示错误。成品使用新文件名，已有文件与源文件受防覆盖保护。某个片段短到在输出帧率下没有画面时，应用会要求扩大区间。若处理中出现错误，会尝试收尾并提示可能不完整的输出位置。

自动验证使用合成素材。四种录制文件和五种导出文件在 `work/runs/formats/`，剪辑、播放和 GUI 样片在 `work/runs/phase6/`。手工播放步骤见 [播放器验收](../tests/acceptance/player.md)，实际结果见 [阶段报告](bootstrap-verification.md#phase-6-五格式播放与剪辑)。
