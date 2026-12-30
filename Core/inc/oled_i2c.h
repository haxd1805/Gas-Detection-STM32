#ifndef __OLED_I2C_H
#define __OLED_I2C_H

#include "stm32f10x.h"
#include <stdint.h>

/* Dia chi I2C 8-bit cua OLED SSD1306 (0x3C << 1 = 0x78, mot so module la 0x7A) */
#define OLED_I2C_PORT        I2C1
#define OLED_I2C_ADDR        0x78U
#define OLED_WIDTH           128U
#define OLED_PAGES           8U      /* 64 pixel / 8 = 8 dong (page 0..7) */

void OLED_Init(void);
void OLED_Clear(void);
void OLED_ClearPage(uint8_t page);
void OLED_SetCursor(uint8_t x, uint8_t page);
void OLED_PutChar(char c);
void OLED_PutString(uint8_t x, uint8_t page, const char *str);
void OLED_ShowGasUI(uint16_t adc_val, uint8_t alarm_active);

#endif /* __OLED_I2C_H */