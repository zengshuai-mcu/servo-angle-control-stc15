/*==================================================================
 * 题目9  舵机角度控制   (STC15W4K32S4 / AiCube + Keil + Proteus)
 *
 * 功能: 4x4 矩阵键盘设定角度 -> LCD1602 显示 -> 增强型 PWM 驱动舵机, 精度 1 度
 *
 * ----------------------------------------------------------------
 * 【重要】本文件刻意"不调用" AiCube 生成的 SYS_Init() / PORTx_Init() /
 * PWM_Init(), 而是像已验证通过的 lcdtest.c 那样直接写端口模式寄存器。
 * 原因: AiCube 生成的初始化会打开扩展寄存器访问(EAXFR)并写一批扩展
 * SFR, 在 Proteus 的 STC15W4K32S4 模型上会导致 LCD1602 不显示、
 * 键盘读不到电平。改成显式初始化后行为完全可控。
 *
 * 端口模式约定:  M1=0, M0=1 -> 推挽输出;  M1=0, M0=0 -> 准双向口
 *================================================================*/

#include "config.h"

/*<<AICUBE_USER_GLOBAL_DEFINE_BEGIN>>*/

/* 键位索引(0..15, 行*4+列) -> 键值。放在 CODE 空间, 不依赖启动代码初始化 */
static u8 code KeyTab[16] =
{
    1,        2,        3,        KEY_A,     /* 行 A:  1  2  3  A  */
    4,        5,        6,        KEY_B,     /* 行 B:  4  5  6  B  */
    7,        8,        9,        KEY_C,     /* 行 C:  7  8  9  C  */
    KEY_STAR, 0,        KEY_HASH, KEY_D      /* 行 D:  *  0  #  D  */
};

/*<<AICUBE_USER_GLOBAL_DEFINE_END>>*/


/*==================================================================
 * 延时  ——  与已验证通过的 lcdtest.c 逐字相同
 *================================================================*/
static void dly_us(uint16_t n)
{
    while (n--)
    {
        NOP(20);
    }
}

static void dly_ms(uint16_t n)
{
    uint16_t i;
    while (n--)
    {
        i = 8000;            /* 24MHz 1T 下约 1.3ms, 保证 LCD 指令执行时间 */
        while (i--);
    }
}

/*==================================================================
 * 扩展寄存器(XFR)访问开关
 * 每次写完 PWM 寄存器立刻关回去, 避免 EAXFR=1 期间影响 LCD / 键盘端口
 *================================================================*/
static void xfr_on(void)
{
    P_SW2 |= 0x80;           /* EAXFR = 1 */
}

static void xfr_off(void)
{
    P_SW2 &= ~0x80;          /* EAXFR = 0 */
}

/*==================================================================
 * LCD1602 底层  ——  与已验证通过的 lcdtest.c 逐字相同
 *================================================================*/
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

/* 在指定位置显示 3 位角度值, 右对齐, 不足位补空格 */
static void lcd_num3(u8 row, u8 col, u8 num)
{
    lcd_goto(row, col);
    lcd_dat((num >= 100) ? (u8)('0' + num / 100)       : (u8)' ');
    lcd_dat((num >= 10)  ? (u8)('0' + (num / 10) % 10) : (u8)' ');
    lcd_dat((u8)('0' + num % 10));
}

static void lcd_init(void)
{
    dly_ms(50);              /* 上电等待, 远大于 15ms 最小值 */
    lcd_cmd(0x38);           /* 8 位总线, 2 行, 5x8 点阵 */
    dly_ms(10);
    lcd_cmd(0x38);
    dly_ms(10);
    lcd_cmd(0x38);           /* 第三次, 确保可靠进入 8 位模式 */
    dly_ms(10);
    lcd_cmd(0x0C);           /* 开显示, 关光标, 不闪烁 */
    lcd_cmd(0x06);           /* 地址自增, 画面不移动 */
    lcd_cmd(0x01);           /* 清屏 */
    dly_ms(10);
}

/*==================================================================
 * 键盘原始扫描  ——  与已验证通过的 lcdtest.c 逐字相同
 * 返回 0x00..0x0F = 键位索引(行*4+列), 0xFF = 无按键
 *================================================================*/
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
        switch (r)                     /* 逐行拉低 */
        {
            case 0: KEY_ROW_A = 0; break;
            case 1: KEY_ROW_B = 0; break;
            case 2: KEY_ROW_C = 0; break;
            case 3: KEY_ROW_D = 0; break;
        }
        dly_us(20);                    /* 等待列线电平稳定 */

        if (KEY_COL_1 == 0) { key = (u8)(r * 4 + 0); }
        if (KEY_COL_2 == 0) { key = (u8)(r * 4 + 1); }
        if (KEY_COL_3 == 0) { key = (u8)(r * 4 + 2); }
        if (KEY_COL_4 == 0) { key = (u8)(r * 4 + 3); }

        switch (r)                     /* 恢复该行为高电平 */
        {
            case 0: KEY_ROW_A = 1; break;
            case 1: KEY_ROW_B = 1; break;
            case 2: KEY_ROW_C = 1; break;
            case 3: KEY_ROW_D = 1; break;
        }
    }

    return key;
}

/*==================================================================
 * 舵机 PWM (增强型 PWM 通道 2 -> P3.7)
 *
 * PWM 时钟 = FOSC / (PS+1) = 24MHz / 16 = 1.5MHz
 * 周期计数 PWMC = 29999  ->  20ms (50Hz)
 * 脉宽计数值 N(θ) = 750 + 3000 * θ / 180
 *   θ = 0°   ->  750  -> 0.5ms
 *   θ = 90°  -> 2250  -> 1.5ms
 *   θ = 180° -> 3750  -> 2.5ms
 *================================================================*/
static void servo_init(void)
{
    xfr_on();

    PWMCKS = SERVO_PWM_PSC;                    /* SELT2=0 用系统时钟, PS=15 */
    PWMCH  = (u8)(SERVO_PERIOD >> 8);          /* 周期高字节 */
    PWMCL  = (u8)(SERVO_PERIOD & 0xFF);        /* 周期低字节 */

    PWM_C2_SwitchP37();                        /* PWM2 输出引脚选 P3.7 */
    PWM_DisableC2Int();                        /* 不用 PWM2 中断 */

    PWM2T1 = 0;                                /* 翻转点1: 计数到 0 变高 */
    PWM2T2 = SERVO_CNT_MIN;                    /* 翻转点2: 计数到 750 变低 */

    PWMCFG = 0x00;                             /* C2INI=0, PWM2 初始为低(正相) */
    PWMIF  = 0x00;                             /* 清中断标志 */

    PWM_EnableC2Output();                      /* ENC2O=1, 允许从引脚输出 */
    PWM_Enable();                              /* ENPWM=1, 启动计数器 */

    xfr_off();
}

static void servo_angle(u8 angle)
{
    uint16_t cnt;

    if (angle > SERVO_ANGLE_MAX)
    {
        angle = SERVO_ANGLE_MAX;
    }

    cnt = (uint16_t)(SERVO_CNT_MIN
        + (uint16_t)((uint32_t)angle * (SERVO_CNT_MAX - SERVO_CNT_MIN) / SERVO_ANGLE_MAX));

    /* 写翻转点后重启计数器, 让 Proteus 模型锁存新的脉宽值。
     * 关键: 调用间隔必须 > 20ms(见主循环 dly_ms(25)), 这样每次重启
     * 之后至少能输出一个完整的 20ms 周期, 舵机才能正确识别脉宽。
     * 原来间隔只有 12ms, 周期被反复掐断, 所以"时好时坏、乱转"。 */
    xfr_on();
    PWM_Disable();
    PWM2T2 = cnt;
    PWM_Enable();
    xfr_off();
}

/*==================================================================
 * 主函数
 *================================================================*/
void main(void)
{
    u8  raw, last;
    u8  key;
    u8  setAngle, curAngle, inBuf, inDigits, editing;
    uint16_t tmp;

    /* ---------- 1. 先做 PWM 初始化(需要 EAXFR=1), 做完立刻关回 ---------- */
    servo_init();

    /* ---------- 2. 端口模式: 与已验证通过的 lcdtest.c 完全一致 ---------- */
    P0M0 = 0x07;  P0M1 = 0x00;      /* P0.0~P0.2 推挽 (LCD RS/RW/EN)              */
    P2M0 = 0xFF;  P2M1 = 0x00;      /* P2 全推挽   (LCD D0~D7)                   */
    P1M0 = 0x0F;  P1M1 = 0x00;      /* P1.0~P1.3 推挽(键盘行), P1.4~P1.7 准双向(列) */
    P3M0 = 0x00;  P3M1 = 0x00;      /* P3.7 保持准双向口:
                                     * 推挽模式在 Proteus 的 STC15 模型上会覆盖
                                     * PWM 外设输出, 舵机完全收不到脉冲。       */

    P0 = 0xF8;                      /* RS/RW/EN 低, P0.3~P0.7 高                 */
    P2 = 0x00;
    P1 = 0xFF;                      /* 行线空闲高, 列线锁存高                    */

    /* ---------- 3. 状态变量显式初始化(不依赖启动代码拷贝) ---------- */
    setAngle = 90;
    curAngle = 90;
    inBuf    = 0;
    inDigits = 0;
    editing  = 0;
    last     = 0xFF;

    /* ---------- 4. LCD 初始化并显示固定框架 ---------- */
    lcd_init();

    lcd_goto(0, 0);  lcd_str("SET ANGLE:");
    lcd_goto(0, 13); lcd_str("deg");
    lcd_goto(1, 0);  lcd_str("CUR ANGLE:");
    lcd_goto(1, 13); lcd_str("deg");

    lcd_num3(0, 10, setAngle);
    lcd_num3(1, 10, curAngle);

    /* ---------- 5. 舵机初始定位 ---------- */
    servo_angle(curAngle);

    /* ---------- 6. 主循环 ---------- */
    while (1)
    {
        raw = key_raw();

        if (raw != last)                 /* 键位发生变化(按下或松开) */
        {
            last = raw;

            if (raw != 0xFF)             /* 确有键按下 */
            {
                key = KeyTab[raw];

                if (key <= 9)            /* 数字键 0~9: 逐位输入 */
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
                else if (key == KEY_STAR) /* * 键: 清除重输 */
                {
                    editing  = 1;
                    inBuf    = 0;
                    inDigits = 0;
                }
                else if (key == KEY_HASH) /* # 键: 确认 */
                {
                    if (inDigits > 0)
                    {
                        setAngle = inBuf;
                    }
                    editing  = 0;
                    inBuf    = 0;         /* 必须清空, 否则再按 # 会把旧角度重新赋一遍 */
                    inDigits = 0;
                }

                /* 刷新第 1 行设定值 */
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

        /* 设定角与当前角不一致时, 逐步逼近(每步 1 度) */
        if (curAngle != setAngle)
        {
            if (curAngle < setAngle) { curAngle++; }
            else                     { curAngle--; }

            servo_angle(curAngle);
            lcd_num3(1, 10, curAngle);

            dly_ms(25);                    /* 必须 > 20ms PWM 周期 */
        }
    }
}
