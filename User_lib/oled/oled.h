#ifndef __OLED_H
#define __OLED_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* =========================================================================
 * SSD1306 128x64 OLED driver for STM32 HAL + hardware I2C (hi2c2)
 *
 * Wiring (CubeMX I2C2):
 *   PB10 = I2C2_SCL, PB11 = I2C2_SDA
 *   OLED VCC -> 3.3V, GND -> GND
 *
 * Notes:
 *   - Call OLED_Init() AFTER MX_I2C2_Init() in main.c.
 *   - OLED_Clear() only clears the RAM buffer (GRAM).
 *     Call OLED_Refresh() afterwards to push the buffer to the panel.
 *   - OLED_ShowString()/OLED_ShowChar()/OLED_ShowNum() only draw into GRAM.
 *     Call OLED_Refresh() once after finishing a frame / menu page.
 *   - Coordinate convention (3-parameter API):
 *       x : pixel column, 0 .. 127 (left -> right)
 *       y : pixel row,    0 .. 63  (top -> bottom, 0 is the top row)
 *     An 8x16 character occupies 8 columns and 16 rows, so use
 *     y = 0, 16, 32, 48 for tidy 4-line text.
 *   - Only HAL_Delay() inside OLED_Init() (100 ms power-on settle).
 *     No delay inside any display function, safe to call under FreeRTOS.
 * ========================================================================= */

/* 8-bit I2C slave address as required by HAL:
 *   7-bit 0x3C -> 0x78 (default), 7-bit 0x3D -> 0x7A.
 * Override with a compiler define if your module uses 0x3D. */
#ifndef OLED_I2C_ADDR
#define OLED_I2C_ADDR       0x78U
#endif

/* Per-transfer HAL I2C timeout in milliseconds (never wait forever). */
#ifndef OLED_I2C_TIMEOUT
#define OLED_I2C_TIMEOUT    100U
#endif

/* Panel geometry */
#define OLED_WIDTH          128U
#define OLED_HEIGHT         64U
#define OLED_PAGES          (OLED_HEIGHT / 8U)   /* 8 pages */

/* Control bytes of the SSD1306 I2C protocol */
#define OLED_CTRL_CMD       0x00U   /* Co=0, D/C#=0 : following bytes are commands */
#define OLED_CTRL_DATA      0x40U   /* Co=0, D/C#=1 : following bytes are GDDRAM data */

/* ---- Life cycle -------------------------------------------------------- */
void OLED_Init(void);            /* Init panel + clear GRAM + refresh (has 100 ms delay) */
void OLED_Clear(void);           /* Clear GRAM only, does NOT touch the panel */
void OLED_Refresh(void);         /* Push all 8 pages x 128 columns of GRAM to panel */
void OLED_Refresh_Gram(void);    /* Alias of OLED_Refresh(), for libraries using this name */

/* ---- Low level --------------------------------------------------------- */
void OLED_WriteCmd(uint8_t cmd);                        /* Control byte 0x00, 1 command */
void OLED_WriteData(const uint8_t *data, uint16_t len); /* Control byte 0x40, len data bytes */
void OLED_SetPos(uint8_t page, uint8_t col);            /* page 0..7, col 0..127 */

/* ---- Drawing into GRAM (call OLED_Refresh() to show) -------------------- */
void OLED_ShowChar(uint8_t x, uint8_t y, char chr);
void OLED_ShowString(uint8_t x, uint8_t y, const char *str);
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len); /* zero-padded */
void OLED_DrawPoint(uint8_t x, uint8_t y, uint8_t color);           /* color: 0=off, non-0=on */

#ifdef __cplusplus
}
#endif

#endif /* __OLED_H */
