#ifndef LCD1602_I2C_H
#define LCD1602_I2C_H

#include <stdint.h>
#include <stdbool.h>

// I2C settings
#define LCD_I2C_BASE   I2C1_BASE
#define LCD_ADDR       0x27    // change to 0x3F if needed

// Control bits (PCF8574)
#define RS 0x01
#define EN 0x04
#define BL 0x08

// Functions
void LCD_Init(void);
void LCD_Clear(void);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_PrintChar(char c);
void LCD_PrintString(char *str);
void LCD_BacklightOn(void);
void LCD_BacklightOff(void);
void LCD_PrintInt(int value);


#endif
