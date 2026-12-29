#include "oled.h"
#include "oledfont.h"
#include <string.h>   /* memset, NULL */
/* CubeMX generates i2c.h when "Generate peripheral initialization as a pair of
 * .c/.h files per peripheral" is enabled. If your project keeps hi2c2 in main.h
 * instead, replace the line below with:  #include "main.h" */
#include "i2c.h"

/* Hardware I2C handle: PB10 = I2C2_SCL, PB11 = I2C2_SDA */
#define OLED_I2C_HANDLE     (&hi2c2)

/* 8x128 bytes frame buffer = 1024 bytes of RAM */
static uint8_t OLED_GRAM[OLED_PAGES][OLED_WIDTH];

/* ------------------------------------------------------------------------- */
/* Low level: command / data / position                                     */
/* ------------------------------------------------------------------------- */

/* Send a command stream: [START][0x78][0x00][cmd...][STOP] */
void OLED_WriteCmd(uint8_t cmd)
{
    (void)HAL_I2C_Mem_Write(OLED_I2C_HANDLE,
                            OLED_I2C_ADDR,
                            OLED_CTRL_CMD,
                            I2C_MEMADD_SIZE_8BIT,
                            &cmd,
                            1U,
                            OLED_I2C_TIMEOUT);
}

/* Send several commands in one I2C transaction (used by init / SetPos). */
static void OLED_WriteCmdList(const uint8_t *cmds, uint16_t len)
{
    if ((cmds == NULL) || (len == 0U)) {
        return;
    }
    (void)HAL_I2C_Mem_Write(OLED_I2C_HANDLE,
                            OLED_I2C_ADDR,
                            OLED_CTRL_CMD,
                            I2C_MEMADD_SIZE_8BIT,
                            (uint8_t *)cmds,
                            len,
                            OLED_I2C_TIMEOUT);
}

/* Send GDDRAM data: [START][0x78][0x40][data...][STOP] */
void OLED_WriteData(const uint8_t *data, uint16_t len)
{
    if ((data == NULL) || (len == 0U)) {
        return;
    }
    (void)HAL_I2C_Mem_Write(OLED_I2C_HANDLE,
                            OLED_I2C_ADDR,
                            OLED_CTRL_DATA,
                            I2C_MEMADD_SIZE_8BIT,
                            (uint8_t *)data,
                            len,
                            OLED_I2C_TIMEOUT);
}

/* Set page address (0..7) and column address (0..127). */
void OLED_SetPos(uint8_t page, uint8_t col)
{
    uint8_t cmds[3];

    if ((page >= OLED_PAGES) || (col >= OLED_WIDTH)) {
        return;
    }

    cmds[0] = (uint8_t)(0xB0U | page);                  /* page start address */
    cmds[1] = (uint8_t)(0x00U | (col & 0x0FU));         /* lower column nibble */
    cmds[2] = (uint8_t)(0x10U | ((col >> 4) & 0x0FU));  /* higher column nibble */
    OLED_WriteCmdList(cmds, 3U);
}

/* ------------------------------------------------------------------------- */
/* Init / clear / refresh                                                   */
/* ------------------------------------------------------------------------- */

/* Standard SSD1306 128x64 init sequence, page addressing mode. */
static const uint8_t OLED_INIT_CMDS[] =
{
    0xAEU,        /* display off */
    0xD5U, 0x80U, /* clock divide ratio / oscillator frequency */
    0xA8U, 0x3FU, /* multiplex ratio = 63 (64 rows) */
    0xD3U, 0x00U, /* display offset = 0 */
    0x40U,        /* display start line = 0 */
    0x8DU, 0x14U, /* charge pump: enable */
    0x20U, 0x02U, /* memory addressing mode: page addressing */
    0xA1U,        /* segment remap: column 127 -> SEG0 */
    0xC8U,        /* COM output scan direction: remapped */
    0xDAU, 0x12U, /* COM pins hardware configuration */
    0x81U, 0xCFU, /* contrast */
    0xD9U, 0xF1U, /* pre-charge period */
    0xDBU, 0x40U, /* VCOMH deselect level */
    0xA4U,        /* entire display on: follow RAM content */
    0xA6U,        /* normal display (not inverted) */
    0x2EU,        /* deactivate scroll */
    0xAFU         /* display on */
};

void OLED_Init(void)
{
    /* Power-on settle time: the ONLY delay in this driver.
     * Call OLED_Init() before starting the RTOS scheduler, or inside a task
     * that can tolerate a 100 ms blocking delay once at startup. */
    HAL_Delay(100U);

    OLED_WriteCmdList(OLED_INIT_CMDS, (uint16_t)sizeof(OLED_INIT_CMDS));

    OLED_Clear();     /* clear GRAM */
    OLED_Refresh();   /* push blank frame to panel */
}

/* Clear the RAM buffer only. Call OLED_Refresh() to update the panel. */
void OLED_Clear(void)
{
    (void)memset(OLED_GRAM, 0, sizeof(OLED_GRAM));
}

/* Push the whole 8 pages x 128 columns buffer to the panel. */
void OLED_Refresh(void)
{
    uint8_t page;

    for (page = 0U; page < OLED_PAGES; page++) {
        OLED_SetPos(page, 0U);
        OLED_WriteData(OLED_GRAM[page], OLED_WIDTH);
    }
}

void OLED_Refresh_Gram(void)
{
    OLED_Refresh();
}

/* ------------------------------------------------------------------------- */
/* Drawing into GRAM                                                        */
/* ------------------------------------------------------------------------- */

/* Draw one 8x16 ASCII character.
 * x: pixel column 0..127, y: pixel row 0..63 (top of the glyph).
 * Only writes GRAM; call OLED_Refresh() to show the result. */
void OLED_ShowChar(uint8_t x, uint8_t y, char chr)
{
    uint8_t idx;
    uint8_t off;
    uint8_t page;
    uint8_t i;

    if (x >= OLED_WIDTH) {
        return;
    }

    idx = (uint8_t)chr;
    if ((idx < 0x20U) || (idx > 0x7EU)) {
        idx = (uint8_t)'?';     /* non-printable / non-ASCII fallback */
    }
    idx = (uint8_t)(idx - 0x20U);   /* font table starts at ASCII 0x20 */

    off  = (uint8_t)(y & 0x07U);    /* vertical offset inside the page */
    page = (uint8_t)(y >> 3);       /* starting page */

    for (i = 0U; i < 8U; i++) {
        uint8_t col = (uint8_t)(x + i);
        uint32_t bits;

        if (col >= OLED_WIDTH) {
            break;
        }

        /* 16 vertical pixels of this column -> 32-bit value, then shift
         * down by the in-page offset so any y is supported. */
        bits = (uint32_t)OLED_F8X16[idx][i] |
               ((uint32_t)OLED_F8X16[idx][i + 8U] << 8);
        bits <<= off;

        if (page < OLED_PAGES) {
            OLED_GRAM[page][col] = (uint8_t)(bits & 0xFFU);
        }
        if ((uint8_t)(page + 1U) < OLED_PAGES) {
            OLED_GRAM[page + 1U][col] = (uint8_t)((bits >> 8) & 0xFFU);
        }
        if ((off != 0U) && ((uint8_t)(page + 2U) < OLED_PAGES)) {
            OLED_GRAM[page + 2U][col] = (uint8_t)((bits >> 16) & 0xFFU);
        }
    }
}

/* Draw a NUL-terminated ASCII string, 8x16 font, 8 pixels per character.
 * x: pixel column 0..127, y: pixel row 0..63 (use 0/16/32/48).
 * Characters that do not fit on the right are dropped.
 * Only writes GRAM; call OLED_Refresh() to show the result. */
void OLED_ShowString(uint8_t x, uint8_t y, const char *str)
{
    if (str == NULL) {
        return;
    }

    while (*str != '\0') {
        if (((uint16_t)x + 8U) > (uint16_t)OLED_WIDTH) {
            break;
        }
        OLED_ShowChar(x, y, *str);
        x = (uint8_t)(x + 8U);
        str++;
    }
}

/* Show an unsigned number, zero-padded to len digits.
 * Example: OLED_ShowNum(0, 0, 25, 3) -> "025". */
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len)
{
    uint8_t i;
    uint8_t digit;
    uint8_t pos;

    if ((x >= OLED_WIDTH) || (len == 0U)) {
        return;
    }

    /* Clamp to the number of digits that fit on screen. */
    if (len > (uint8_t)((OLED_WIDTH - x) / 8U)) {
        len = (uint8_t)((OLED_WIDTH - x) / 8U);
    }

    /* Draw from the least significant digit (rightmost) to the left. */
    for (i = 0U; i < len; i++) {
        digit = (uint8_t)(num % 10U);
        pos   = (uint8_t)(len - 1U - i);
        OLED_ShowChar((uint8_t)(x + (uint8_t)(pos * 8U)), y,
                      (char)('0' + digit));
        num /= 10U;
    }
}

/* Set / clear one pixel in GRAM. color: 0 = off, non-0 = on. */
void OLED_DrawPoint(uint8_t x, uint8_t y, uint8_t color)
{
    uint8_t page;
    uint8_t mask;

    if ((x >= OLED_WIDTH) || (y >= OLED_HEIGHT)) {
        return;
    }

    page = (uint8_t)(y >> 3);
    mask = (uint8_t)(1U << (y & 0x07U));

    if (color != 0U) {
        OLED_GRAM[page][x] |= mask;
    } else {
        OLED_GRAM[page][x] &= (uint8_t)(~mask);
    }
}
