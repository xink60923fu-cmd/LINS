# AI聚合工作台 0.5.4-security1

本仓库包含 **AI聚合工作台 0.5.4-security1（最终交付包）** 的源代码、说明文档及最终交付复核报告。

本版本已移除「工作量计算器」入口、页面资源、独立浏览器数据配置和相关打包引用；其余 AI 工作台、账号管理、固定分屏、截图、下载中心、图片工作室、图文收藏、批量编号、配色生成器及达芬奇补丁还原 BAT 均已保留。

## 下载安装包

请前往本仓库右侧 **[Releases](../../releases)** 页面下载 `v0.5.4-security1` 发行版安装包：
- Windows 安装版：`AIHub-0.5.4-security1-Setup.exe`（原名：`AI聚合工作台-0.5.4-security1-安装版.exe`）
- Windows 便携版：`AIHub-0.5.4-security1-Portable.exe`（原名：`AI聚合工作台-0.5.4-security1.exe`）
- Mac 压缩包：`AIHub-0.5.4-security1-Mac.zip`（原名：`AI聚合工作台-0.5.4-security1-Mac.zip`）

## 目录结构

- `Windows/源码/`：Windows C11/Win32 原生客户端源码、内嵌工具页及构建脚本（详见 `Windows/源码/README.md`；已去除与 Release 重复的 EXE 副本）
- `Windows/audit_scan.py`：辅助审核扫描脚本
- `Mac/源码/`：Mac Swift/AppKit/WebKit 客户端源码、启动脚本、打包脚本及说明文档
- `安全审核报告.pdf`：最终交付复核与功能移除记录（结论：有条件通过）
- `说明.txt`：最终交付包说明
- `完整源码.zip`：保留原始完整源码包及目录结构
- `源码.txt`：可读文本源码合并版

## 注意事项

- Mac 需要 macOS 14+ 与 Apple 命令行工具，尚未在 macOS 实机完成编译运行验收。
- Windows / Mac 程序尚未签名。
- 升级不会自动删除旧版本遗留的 `WorkProfile` 本地目录；新版不再访问该目录，确认无需保留后可自行备份并删除。
- 复核结论为“有条件通过”，具体限制与待决定项请查看 `安全审核报告.pdf`。
