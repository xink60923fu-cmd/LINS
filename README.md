# AI聚合工作台 0.5.4-security1

本仓库包含 **AI聚合工作台 0.5.4-security1** 的完整源代码、文档及安全审核报告。

## 下载安装包

请前往本仓库右侧 **[Releases](../../releases)** 页面下载 `v0.5.4-security1` 发行版安装包：
- Windows 安装版：`AIHub-0.5.4-security1-Setup.exe`（原名：`AI聚合工作台-0.5.4-security1-安装版.exe`）
- Windows 便携版：`AIHub-0.5.4-security1-Portable.exe`（原名：`AI聚合工作台-0.5.4-security1.exe`）
- Mac 压缩包：`AIHub-0.5.4-security1-Mac.zip`（原名：`AI聚合工作台-0.5.4-security1-Mac.zip`）

## 目录结构

- `Windows/源码/`：Windows C11/Win32 原生客户端源码、内嵌工具页及构建脚本（详见 `Windows/源码/README.md`）
- `Mac/源码/`：Mac Swift/AppKit/WebKit 客户端源码及说明文档
- `安全审核报告.pdf`：本次安全审核报告（结论：有条件通过）
- `说明.txt`：交付包说明
- `完整源码.zip`：保留原始完整源码包及目录结构
- `源码.txt`：可读文本源码合并版

## 注意事项

- Mac 包尚未在 macOS 实机完成编译运行验收。
- Windows/Mac 程序尚未签名。
- 安全审核结论为“有条件通过”，具体限制与待决定项请查看 `安全审核报告.pdf`。
