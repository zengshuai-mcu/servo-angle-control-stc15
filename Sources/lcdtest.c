/*==================================================================
 * LCD1602 SELF-TEST  (ASCII only, GBK-safe)
 * Purpose : verify that the LCD1602 (LM016L) is wired correctly and
 *           that the MCU is running.  Does NOT use PWM / servo.
 *
 * Line 1 : "LCD1602 TEST"
 * Line 2 : "CNT:000 K:FF"
 *           CNT = free running counter 0..999 (proves MCU is alive)
 *           K   = raw key index (00..0F) or FF when no key pressed
 *                 00..03 = row A (top)    col 1..4
 *                 04..07 = row B
 *                 08..0B = row C
 *                 0C..0F = row D (bottom)
 *================================================================*/

#include "config.h"

/*---------------- delays (generous, 24MHz 1T) ----------------*/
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
        i = 8000;
        while (i--);
    }
}

/*---------------- LCD1602 low level ----------------*/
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
    lcd_cmd((row == 0) ? (0x80 + col) : (0xC0 + col));
}

static void lcd_str(char *s)
{
    while (*s)
    {
        lcd_dat((u8)*s++);
    }
}

static void lcd_hex2(u8 v)
{
    u8 h;
    h = (u8)(v >> 4);
    lcd_dat((h < 10) ? (u8)('0' + h) : (u8)('A' + h - 10));
    h = (u8)(v & 0x0F);
    lcd_dat((h < 10) ? (u8)('0' + h) : (u8)('A' + h - 10));
}

static void lcd_init(void)
{
    dly_ms(50);            /* power-on wait, well above the 15ms minimum */
    lcd_cmd(0x38);         /* 8-bit bus, 2 lines, 5x8 dots */
    dly_ms(10);
    lcd_cmd(0x38);
    dly_ms(10);
    lcd_cmd(0x38);
    dly_ms(10);
    lcd_cmd(0x0C);         /* display on, cursor off, no blink */
    lcd_cmd(0x06);         /* entry mode: increment, no shift */
    lcd_cmd(0x01);         /* clear */
    dly_ms(10);
}

/*---------------- raw keypad scan (no debounce) ----------------
 * returns 0x00..0x0F = key position (row*4 + col), 0xFF = none
 *--------------------------------------------------------------*/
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

/*---------------- main ----------------*/
void main(void)
{
    uint16_t cnt;
    u8 key;

    /* port modes: M1=0 M0=1 -> push-pull, M1=0 M0=0 -> quasi */
    P0M0 = 0x07;  P0M1 = 0x00;   /* P0.0~P0.2 push-pull (RS/RW/EN) */
    P2M0 = 0xFF;  P2M1 = 0x00;   /* P2 all push-pull (D0~D7)      */
    P1M0 = 0x0F;  P1M1 = 0x00;   /* P1.0~P1.3 push-pull (rows)    */
                                /* P1.4~P1.7 quasi (cols, pull-up)*/

    P0 = 0xF8;                  /* RS/RW/EN low, P0.3~P0.7 high  */
    P2 = 0x00;
    P1 = 0xFF;                  /* rows idle high, cols latch high*/

    lcd_init();

    lcd_goto(0, 0);
    lcd_str("LCD1602 TEST");

    cnt = 0;

    while (1)
    {
        key = key_raw();

        lcd_goto(1, 0);
        lcd_str("CNT:");
        lcd_dat((u8)('0' + (cnt / 100) % 10));
        lcd_dat((u8)('0' + (cnt / 10) % 10));
        lcd_dat((u8)('0' + (cnt % 10)));
        lcd_str(" K:");
        lcd_hex2(key);

        cnt++;
        if (cnt > 999)
        {
            cnt = 0;
        }

        dly_ms(200);
    }
}
