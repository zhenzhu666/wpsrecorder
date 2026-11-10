# wpsrecorder Windows x64 解压安装

1. 将交付 ZIP 完整解压到新的可写目录，保留目录结构。
2. 打开 `exe_cli/wpsrecorder.exe`。录制前可在 GUI 选择范围、音源和保存路径。交互录制时按 Windows 选择器提示授权。
3. 在 PowerShell 中运行 `.\exe_cli\wpsrecorder_cli.exe --version` 或 `.\exe_cli\wpsrecorder_cli.exe --status`。Windows 拒绝程序式捕获时，定时录制可显式传入 `--pick-target`。
4. `sample/` 中的样片可在 GUI 的 **Playback and editing** 打开。可录制和导出 MP4、MOV、AVI、FLV，WAV 是纯音频导出。
5. 退出应用后可移除解压目录。成品视频保存到用户指定目录。保存的应用设置独立于解压目录。

解压式安装保留应用旁的 Qt、FFmpeg、VC 运行库和 Qt 插件，无需把目录加入全局 PATH。目标平台为 Windows 10 1903+ 或 Windows 11 x64。`licenses/` 内有第三方随包说明，`SHA256SUMS.txt` 可用于核对解压内容。

FFmpeg 构建标识为 `n9.0.2-47-gb204e94e90-20261106`，随包包含上游许可。 [FFmpeg 源码修订](https://github.com/FFmpeg/FFmpeg/tree/b204e94e90) · [BtbN 构建工程](https://github.com/BtbN/FFmpeg-Builds)

## 构建者复跑

从源码根目录运行现有 Release 构建，再指定一个新的项目内安装路径。

```powershell
cmake --build work/build-phase3-clean --config Release --parallel 1 -- /nr:false
cmake --install work/build-phase3-clean --config Release --component Runtime --prefix "$PWD/work/install-phase7"
```

以本机已授权且有 `sample.json` 证据的 MP4 和该安装目录为输入，运行 `tools/phase7/create_delivery.py`。它把安装树中的 `bin/` 映射成 ZIP 的 `exe_cli/`，核对样片时长、条目、CRC 与文件哈希。

```powershell
& $py -B tools/phase7/create_delivery.py work/install-phase7 <样片路径> work/delivery/wpsrecorder-basic-0.0.1-win-x64.zip
```

实际回归从 ZIP 重新解压，以仅包含 Windows 系统目录的进程 PATH 启动 GUI 和 CLI。独立干净 Windows 机器复测仍待安排。
