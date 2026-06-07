# Arduino Mega 2560 Graphical RPN Scientific Calculator

基于 `Arduino Mega 2560`（核心 MCU 为 `ATmega2560`）的图形化 `RPN` 科学计算器方案。

本项目采用双显示结构：
- `LCD2004` 负责文本、状态、菜单与历史摘要显示
- `ST7920` 负责图形、栈可视化与图形辅助界面显示

输入部分采用 `10x10` 直连矩阵键盘，目标是尽量减少高频功能的按键复用，提升真机操作效率。存储部分保留 `TF / MicroSD` 卡，用于保存历史算式与结果日志。

## 方案概览

- 主控平台：`Arduino Mega 2560`
- 文本显示：`LCD2004`
- 图形显示：`ST7920` 并口模式
- 输入设备：`10x10` 直连矩阵键盘
- 存储介质：`TF / MicroSD` 卡
- 交互模型：`RPN`

## 设计目标

- 做成可真实落地的嵌入式硬件计算器，而不是桌面演示程序
- 保持工程可维护，按模块拆分显示、键盘、存储与计算核心
- 优先保证高频操作手感，尽量让常用功能拥有独立物理按键
- 为历史浏览、图形辅助、程序员模式和维护模式预留扩展空间

## 文档入口

- [PRD](./docs/PRD.md)
- [IO 接线说明](./docs/IO.md)
- [键盘说明](./docs/KEYBOARD.md)
- [项目文件树建议](./docs/PROJECT_TREE.md)

## 当前方案特征

- 双屏分工明确，文本信息与图形信息分开显示
- 键盘由主控直接扫描，适合 `Mega2560` 的引脚资源
- `D0 / D1` 保留给 `Serial` 下载与调试，`Serial1 / Serial2 / Serial3` 作为后续外设扩展资源
- `TF` 卡日志采用 `1.txt / 2.txt / 3.txt ...` 顺延命名
- 软件架构按 `App / Keyboard / Display / Storage / CalculatorCore / Diagnostics` 分层组织
