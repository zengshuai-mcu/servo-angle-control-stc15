//<<AICUBE_USER_HEADER_REMARK_BEGIN>>
////////////////////////////////////////
// 在此添加用户文件头说明信息
// 文件名称: config.h
// 文件描述: 题目9 舵机角度控制 —— 全局配置与引脚定义
// 文件版本: V1.0
////////////////////////////////////////
//<<AICUBE_USER_HEADER_REMARK_END>>


#ifndef __CONFIG_H__
#define __CONFIG_H__


//<<AICUBE_USER_DEFINE_BEGIN>>
// 在此添加用户宏定义

/*================ LCD1602 (LM016L) 引脚分配 ================*/
/* LCD 使用 P2.0~P2.7 连接数据线，P0.0~P0.2 控制接口。 */
#define LCD_BUS                 P2      // D0~D7 接 P2.0~P2.7, 8 位并行总线
#define LCD_RS                  P00     // 寄存器选择: 0=指令, 1=数据
#define LCD_RW                  P01     // 读写选择: 恒为 0, 只写不读
#define LCD_EN                  P02     // 使能脉冲

/*================ 4x4 矩阵键盘 (16 键) 引脚分配 ================
 * 原理图上用 16 个 BUTTON 搭成 4 行 x 4 列矩阵:
 *   4 根行线 -> P1.0 ~ P1.3 (推挽输出, 逐行拉低)
 *   4 根列线 -> P1.4 ~ P1.7 (准双向口, 内部上拉, 读电平)
 * 若实际接线把"行"接在 P1.4~P1.7、"列"接在 P1.0~P1.3,
 * 只需把 KEYPAD_SWAP_ROW_COL 改成 1, 其余代码不用动。
 *=============================================================*/
#define KEYPAD_SWAP_ROW_COL     0

#if (KEYPAD_SWAP_ROW_COL == 0)
#define KEY_ROW_A               P10     // 键盘行线 A (最上一行)
#define KEY_ROW_B               P11     // 键盘行线 B
#define KEY_ROW_C               P12     // 键盘行线 C
#define KEY_ROW_D               P13     // 键盘行线 D (最下一行)
#define KEY_COL_1               P14     // 键盘列线 1 (最左一列)
#define KEY_COL_2               P15     // 键盘列线 2
#define KEY_COL_3               P16     // 键盘列线 3
#define KEY_COL_4               P17     // 键盘列线 4 (最右一列)
#else
#define KEY_ROW_A               P14
#define KEY_ROW_B               P15
#define KEY_ROW_C               P16
#define KEY_ROW_D               P17
#define KEY_COL_1               P10
#define KEY_COL_2               P11
#define KEY_COL_3               P12
#define KEY_COL_4               P13
#endif

/*================ 舵机 PWM 输出 ================*/
#define SERVO_PIN               P37     // 增强型 PWM 通道 2 输出引脚

/*================ 增强型 PWM 参数 ================
 * PWM 时钟 = FOSC / (PS + 1) = 24MHz / 16 = 1.5MHz
 * 1 个计数 = 1 / 1.5MHz = 0.667us
 * 周期计数 = 30000 -> 30000 * 0.667us = 20ms (50Hz)
 * 脉宽 0.5ms = 750 计数 -> 0 度
 * 脉宽 2.5ms = 3750 计数 -> 180 度
 * 1 度对应 3000 / 180 = 16.67 个计数, 远优于 1 度精度要求
 *==============================================*/
#define SERVO_PWM_PSC           15      // PWM 时钟预分频 PS[3:0] = 15 (即 16 分频)
#define SERVO_PERIOD            29999   // 周期计数值 PWMC = 29999 -> 20ms
#define SERVO_CNT_MIN           750     // 0.5ms 对应的计数值 (0 度)
#define SERVO_CNT_MAX           3750    // 2.5ms 对应的计数值 (180 度)
#define SERVO_ANGLE_MAX         180     // 角度上限

/*================ 按键编码 ================*/
#define KEY_NONE                0xFF    // 无按键
#define KEY_STAR                10      // * 键: 清除输入
#define KEY_HASH                11      // # 键: 确认角度
#define KEY_A                   12      // A 键: 未使用(保留)
#define KEY_B                   13      // B 键: 未使用(保留)
#define KEY_C                   14      // C 键: 未使用(保留)
#define KEY_D                   15      // D 键: 未使用(保留)

//<<AICUBE_USER_DEFINE_END>>


#define __ENCODING              "GB2312" //DO NOT DELETE or MODIFY


#define FOSC                    24000000UL
#define SYSCLK                  FOSC
#define MAIN_Fosc               FOSC

#include <stc15.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include <intrins.h>

#include "def.h"
#include "stc15w_def.h"


//<<AICUBE_USER_INCLUDE_BEGIN>>
// 在此添加用户头文件包含
//<<AICUBE_USER_INCLUDE_END>>


void CLK_Init(void);
void PORT0_Init(void);
void PORT1_Init(void);
void PORT2_Init(void);
void PORT3_Init(void);
void PORT4_Init(void);
void PWM_Init(void);


void SYS_Init(void);
void delay_us(uint16_t us);
void delay_ms(uint16_t ms);



//<<AICUBE_USER_EXTERNAL_DECLARE_BEGIN>>
// 在此添加用户外部函数和外部变量声明

void LCD_Init(void);
void LCD_WriteCmd(u8 cmd);
void LCD_WriteData(u8 dat);
void LCD_SetCursor(u8 row, u8 col);
void LCD_PrintStr(char *s);
void LCD_ShowNum(u8 row, u8 col, u8 num);

u8   Keypad_Scan(void);

void Servo_Init(void);
void Servo_SetAngle(u8 angle);

//<<AICUBE_USER_EXTERNAL_DECLARE_END>>


#endif
