# 基于 STC15W4K32S4 的舵机角度控制系统设计

单片机原理与接口技术实验项目。系统通过 4×4 矩阵键盘设定舵机角度，LCD1602 显示设定值和当前值，STC15W4K32S4 输出舵机控制信号。

## 文件

- `综合应用设计实验报告_舵机角度控制_修订版.docx`：实验报告
- `新工程.pdsprj`：Proteus 原理图工程
- `ServoSoft.uvproj`：软件 PWM 仿真工程
- `ServoAngle.uvproj`：增强型 PWM 工程
- `LcdTest.uvproj`：LCD 与矩阵键盘自检工程
- `Sources/`：C 源码和头文件
- `ServoAngle_SoftPWM.hex`：Proteus 仿真使用的程序
- `ServoAngle.hex`：增强型 PWM 工程生成的程序
- `LcdTest.hex`：LCD 与矩阵键盘自检程序

## Proteus 仿真

在 Proteus 中打开 `新工程.pdsprj`。单片机时钟设置为 24 MHz，程序文件加载 `ServoAngle_SoftPWM.hex`。矩阵键盘数字键输入角度，`*` 清除输入，`#` 确认。

## Keil 编译

使用 Keil C51 分别打开 `ServoSoft.uvproj`、`ServoAngle.uvproj` 或 `LcdTest.uvproj` 并编译。
