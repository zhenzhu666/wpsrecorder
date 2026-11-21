# 基础版交付与解压运行

## Purpose

规定 Windows x64 基础版的解压运行方式、依赖和使用说明，以及交给课程评审的源码、可执行文件和真实录制样片。

## Requirements

### Requirement: Windows x64 解压式交付
分发包 SHALL 包含 `wpsrecorder.exe`、`wpsrecorder_cli.exe`、运行库、必要插件、第三方许可和运行说明。两个程序 SHALL 在受支持的 Windows x64 上从解压目录运行，无需开发环境或改动全局 PATH。

#### Scenario: 使用系统 PATH 启动解压版
- **WHEN** 在可写目录解压分发包并用仅含 Windows 系统目录的进程 PATH 启动
- **THEN** GUI 打开录制页，CLI 返回版本和状态，内置播放器可预览自产文件

### Requirement: 源码与交付文件
课程源码交付 SHALL 包含源码、构建工程、设计和使用文档及 README。分发 ZIP SHALL 包含两个指定可执行文件及一段不超过 3 分钟的实录样片。可执行文件、分发 ZIP 和样片 SHALL 另交。

#### Scenario: 核对课程交付内容
- **WHEN** 核对课程源码提交及本地分发 ZIP
- **THEN** Git 提交包含约定的源码和文档，ZIP 的可执行文件和样片可分别检验
