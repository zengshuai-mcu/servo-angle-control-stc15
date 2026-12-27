# 基于 STC15W4K32S4 的舵机角度控制系统设计

单片机原理与接口技术实验项目。系统通过 4×4 矩阵键盘设定舵机角度，LCD1602 显示设定值和当前值，STC15W4K32S4 输出舵机控制信号。
系统采用模块化架构设计，由 4×4 矩阵键盘完成 0°～180° 目标角度的三位以内十进制整数输入及清除（*）、确认（#）操作；通过 LCD1602（LM016L）液晶屏以 8 位并行方式双行同步显示设定角度与当前控制角度；由 P3.7 引脚输出周期约 20 ms（50 Hz）、高电平脉宽 0.5～2.5 ms 的 PWM 控制信号驱动舵机按 1° 步进平滑逼近目标位置。角度与脉宽满足线性映射关系 T(θ) = 500 + 2000×θ/180 μs，程序采用 32 位无符号整型运算避免浮点开销并保证微秒级输出精度。
## 文件

- `综合应用设计实验报告_舵机角度控制_修订版.docx`：实验报告
- `新工程.pdsprj`：Proteus 原理图工程
- `ServoSoft.uvproj`：软件 PWM 仿真工程
- `ServoAngle.uvproj`：增强型 PWM 工程（未经验证）
- `LcdTest.uvproj`：LCD 与矩阵键盘自检工程,仅仅用来测试
- `Sources/`：C 源码和头文件
- `ServoAngle_SoftPWM.hex`：Proteus 仿真使用的程序
- `ServoAngle.hex`：增强型 PWM 工程生成的程序（未经验证）
- `LcdTest.hex`：LCD 与矩阵键盘自检程序,仅仅用来测试

## Proteus 仿真

在 Proteus 中打开 `新工程.pdsprj`。单片机时钟设置为 24 MHz，程序文件加载 `ServoAngle_SoftPWM.hex`。矩阵键盘数字键输入角度，`*` 清除输入，`#` 确认。

## **proteus原理图**
<img width="2068" height="1169" alt="image" src="https://github.com/user-attachments/assets/1c2d18cd-b31c-4104-ba50-1dc631d0df90" />

                                                矩阵键盘和LED1206功能映射
<img width="856" height="355" alt="image" src="https://github.com/user-attachments/assets/3a799ed6-716f-4f38-ae76-ebeef457fd3f" />

## Keil 编译

使用 Keil C51 分别打开 `ServoSoft.uvproj`、`ServoAngle.uvproj` 或 `LcdTest.uvproj` 并编译。（其中仿真用ServoSoft.uvproj，因为没有实物所以ServoAngle.uvproj尚未能证实，LcdTest.uvproj仅仅用来测试仿真的显示功能）

## **说明**
这是我的第一个项目，记录一下。由老师发布的实验作业，在2026.12.26由我和codex完成。
