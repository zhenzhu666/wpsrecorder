# 自动化评测命令行

## Purpose

规定评测脚本如何调用 wpsrecorder_cli.exe 完成录制与控制，读取状态和资源指标，并据退出码区分成功、参数错误和操作失败。

## Requirements

### Requirement: 基础命令和退出约定
CLI SHALL 支持 `--version`、`--record`、`--start`、`--stop`、`--status`。版本只向标准输出打印一行。定时录制要求有限正数 `--duration`，成功返回须等成片收尾。后台开始须等会话确认就绪。停止须等待现有后台完成收尾。CLI SHALL 拒绝互斥或重复操作、重复开始和空闲停止，错误用非零退出码和标准错误输出报告。录制默认分辨率为 1920×1080、帧率 30、无声、倒计时 0。未显式提供输出时使用已配置的保存目录，缺少两者时提示指定输出。

#### Scenario: 无选择器的主屏评测
- **WHEN** 在可访问的主屏上运行 `--record --duration 3 --output timed.mp4`，再按顺序运行 `--start --output background.mp4`、`--status` 和 `--stop`
- **THEN** 五类命令中的录制与控制过程无需手动授权选择器，两个成片正确落盘，停止后的新查询显示空闲

### Requirement: 单行状态和会话资源指标
`--status` SHALL 向标准输出返回单行 JSON，字段包含 `state`、`duration_sec`、`frames_written`、`avg_fps`、`mem_mb`、`cpu_pct`。状态枚举为 `idle` 或 `recording`。暂停仍显示 `recording`，有效时长和帧数保持。指标 SHALL 来自对应录制工作进程。通信失败 SHALL 报错。

#### Scenario: 无后台及跨进程查询
- **WHEN** 在空闲和录制中分别使用新的 CLI 进程查询
- **THEN** 空闲查询得到合法 JSON，录制中得到同一后台会话的实际指标

### Requirement: 可选范围和空闲截图
CLI 的 `--window HWND` 与 `--region x,y,width,height` SHALL 互斥。区域使用主屏物理像素坐标。定时录制和空闲 PNG 截图支持 `--pick-target` 或 `--pick-display` 授权选择器。用户取消或权限不足 SHALL 报错。空闲截图命令使用 `--snapshot --output <file.png>`。

#### Scenario: 用户选择器确认窗口
- **WHEN** 带窗口句柄和 `--pick-target` 的定时录制在 Windows 选择器确认该窗口
- **THEN** 脚本收到仅包含该目标的成片，选错目标时得到非零退出码
