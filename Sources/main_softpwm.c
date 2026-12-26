/*==================================================================
 * 题目9  舵机角度控制  ——  软件 PWM 保底版
 *
 * 与 main.c 完全相同的 LCD / 键盘逻辑, 唯一区别:
 * 舵机脉冲不用增强型 PWM 外设, 而是直接在 P3.7 上用延时产生。
 * 用途: 万一 Proteus 的 STC15W4K32S4 模型不支持增强型 PWM(XSFR),
 *       硬件 PWM 版舵机不动时, 换用这个 HEX 即可。
 *
 * 脉宽:  N(θ) = 500 + 2000 * θ / 180   (单位 us)
 *   θ = 0°   ->  500us
 *   θ = 90°  -> 1500us
 *   θ = 180° -> 2500us
 * 周期: 约 20ms (50Hz)
 *================================================================*/

#include "config.h"

/*<<AICUBE_USER_GLOBAL_DEFINE_BEGIN>>*/

static u8 code KeyTab[16] =
{
    1,        2,        3,        KEY_A,
    4,        5,        6,        KEY_B,
    7,        8,        9,        KEY_C,
    KEY_STAR, 0,        KEY_HASH, KEY_D
};

/*<<AICUBE_USER_GLOBAL_DEFINE_END>>*/


/*---------------- 延时 (与已验证通过的 lcdtest.c 相同) ----------------*/
static void dly_us(uint16_t n)
{
    while (n--)
    {
        NOP(20);              /* 24MHz 1T 下约 24 个时钟 ≈ 1us */
    }
}

static void dly_ms(uint16_t n)
{
    uint16_t i;
    while (n--)
    {
        i = 8000;
        while (i--);
    }
}

/*---------------- LCD1602 ----------------*/
static void lcd_cmd(u8 c)
{
    LCD_RS  = 0;
    LCD_RW  = 0;
    LCD_BUS = c;
    dly_us(20);
    LCD_EN  = 1;
    dly_us(20);
    LCD_EN  = 0;
    dly_ms(2);
}

static void lcd_dat(u8 d)
{
    LCD_RS  = 1;
    LCD_RW  = 0;
    LCD_BUS = d;
    dly_us(20);
    LCD_EN  = 1;
    dly_us(20);
    LCD_EN  = 0;
    dly_ms(1);
}

static void lcd_goto(u8 row, u8 col)
{
    lcd_cmd((row == 0) ? (u8)(0x80 + col) : (u8)(0xC0 + col));
}

static void lcd_str(char *s)
{
    while (*s)
    {
        lcd_dat((u8)*s++);
    }
}

static void lcd_num3(u8 row, u8 col, u8 num)
{
    lcd_goto(row, col);
    lcd_dat((num >= 100) ? (u8)('0' + num / 100)       : (u8)' ');
    lcd_dat((num >= 10)  ? (u8)('0' + (num / 10) % 10) : (u8)' ');
    lcd_dat((u8)('0' + num % 10));
}

static void lcd_init(void)
{
    dly_ms(50);
    lcd_cmd(0x38);
    dly_ms(10);
    lcd_cmd(0x38);
    dly_ms(10);
    lcd_cmd(0x38);
    dly_ms(10);
    lcd_cmd(0x0C);
    lcd_cmd(0x06);
    lcd_cmd(0x01);
    dly_ms(10);
}

/*---------------- 键盘扫描 (与已验证通过的 lcdtest.c 相同) ----------------*/
static u8 key_raw(void)
{
    u8 r, key;

    key = 0xFF;

    KEY_ROW_A = 1;
    KEY_ROW_B = 1;
    KEY_ROW_C = 1;
    KEY_ROW_D = 1;

    for (r = 0; r < 4; r++)
    {
        switch (r)
        {
            case 0: KEY_ROW_A = 0; break;
            case 1: KEY_ROW_B = 0; break;
            case 2: KEY_ROW_C = 0; break;
            case 3: KEY_ROW_D = 0; break;
        }
        dly_us(20);

        if (KEY_COL_1 == 0) { key = (u8)(r * 4 + 0); }
        if (KEY_COL_2 == 0) { key = (u8)(r * 4 + 1); }
        if (KEY_COL_3 == 0) { key = (u8)(r * 4 + 2); }
        if (KEY_COL_4 == 0) { key = (u8)(r * 4 + 3); }

        switch (r)
        {
            case 0: KEY_ROW_A = 1; break;
            case 1: KEY_ROW_B = 1; break;
            case 2: KEY_ROW_C = 1; break;
            case 3: KEY_ROW_D = 1; break;
        }
    }

    return key;
}

/*---------------- Servo pulse delay ----------------
 * At 24 MHz, NOP(13) is used for an approximately 1 us pulse delay.
 * LCD and keypad timing continues to use dly_us().
 */
static void pulse_us(uint16_t n)
{
    while (n--)
    {
        NOP(13);
    }
}

/*---------------- 软件 PWM: 输出一帧舵机脉冲 ----------------*/
static uint16_t g_pulse_us;      /* 当前脉宽(us) */

static void servo_set(u8 angle)
{
    if (angle > SERVO_ANGLE_MAX)
    {
        angle = SERVO_ANGLE_MAX;
    }
    g_pulse_us = (uint16_t)(500u + (uint16_t)((uint32_t)angle * 2000u / 180u));
}

/*==================================================================
 * 主函数
 *================================================================*/
void main(void)
{
    u8  raw, last, key;
    u8  setAngle, curAngle, inBuf, inDigits, editing;
    uint16_t tmp;

    /* 端口模式: P3.7 强推挽, 主动驱动舵机信号线 */
    P0M0 = 0x07;  P0M1 = 0x00;
    P2M0 = 0xFF;  P2M1 = 0x00;
    P1M0 = 0x0F;  P1M1 = 0x00;
    P3M0 = 0x80;  P3M1 = 0x00;

    P0 = 0xF8;
    P2 = 0x00;
    P1 = 0xFF;
    SERVO_PIN = 0;

    setAngle = 90;
    curAngle = 90;
    inBuf    = 0;
    inDigits = 0;
    editing  = 0;
    last     = 0xFF;

    servo_set(curAngle);

    lcd_init();
    lcd_goto(0, 0);  lcd_str("SET ANGLE:");
    lcd_goto(0, 13); lcd_str("deg");
    lcd_goto(1, 0);  lcd_str("CUR ANGLE:");
    lcd_goto(1, 13); lcd_str("deg");
    lcd_num3(0, 10, setAngle);
    lcd_num3(1, 10, curAngle);

    while (1)
    {
        /* ---- 一帧舵机脉冲: 高电平 = 脉宽, 随后拉低 ---- */
        SERVO_PIN = 1;
        pulse_us(g_pulse_us);
        SERVO_PIN = 0;

        /* ---- 键盘扫描与处理 ---- */
        raw = key_raw();

        if (raw != last)
        {
            last = raw;

            if (raw != 0xFF)
            {
                key = KeyTab[raw];

                if (key <= 9)
                {
                    if (!editing)
                    {
                        editing  = 1;
                        inBuf    = 0;
                        inDigits = 0;
                    }
                    if (inDigits < 3)
                    {
                        tmp = (uint16_t)inBuf * 10 + key;
                        if (tmp <= SERVO_ANGLE_MAX)
                        {
                            inBuf = (u8)tmp;
                            inDigits++;
                        }
                    }
                }
                else if (key == KEY_STAR)
                {
                    editing  = 1;
                    inBuf    = 0;
                    inDigits = 0;
                }
                else if (key == KEY_HASH)
                {
                    if (inDigits > 0)
                    {
                        setAngle = inBuf;
                    }
                    editing  = 0;
                    inBuf    = 0;
                    inDigits = 0;
                }

                if (editing && (inDigits == 0))
                {
                    lcd_goto(0, 10);
                    lcd_dat(' ');
                    lcd_dat(' ');
                    lcd_dat(' ');
                }
                else
                {
                    lcd_num3(0, 10, editing ? inBuf : setAngle);
                }
            }
        }

        /* ---- 角度逐步逼近 ---- */
        if (curAngle != setAngle)
        {
            if (curAngle < setAngle) { curAngle++; }
            else                     { curAngle--; }

            servo_set(curAngle);
            lcd_num3(1, 10, curAngle);
        }

        /* ---- 补足 20ms 帧周期 (脉宽 0.5~2.5ms + 本行约 18ms) ---- */
        dly_ms(14);
    }
}
