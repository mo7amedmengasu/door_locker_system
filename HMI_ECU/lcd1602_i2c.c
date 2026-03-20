#include "lcd1602_i2c.h"
#include "driverlib/i2c.h"
#include "driverlib/sysctl.h"
#include "inc/hw_memmap.h"
// Local backlight state
static uint8_t backlight = BL;

// Low-level I2C write
static void LCD_I2C_Write(uint8_t data)
{
    I2CMasterSlaveAddrSet(LCD_I2C_BASE, LCD_ADDR, false);
    I2CMasterDataPut(LCD_I2C_BASE, data);
    I2CMasterControl(LCD_I2C_BASE, I2C_MASTER_CMD_SINGLE_SEND);
    while(I2CMasterBusy(LCD_I2C_BASE));
}

// Enable pulse
static void LCD_Enable(uint8_t data)
{
    LCD_I2C_Write(data | EN | backlight);
    SysCtlDelay(2000);
    LCD_I2C_Write((data & ~EN) | backlight);
}

// Send 4 bits
static void LCD_Send4Bits(uint8_t data)
{
    LCD_I2C_Write(data | backlight);
    LCD_Enable(data);
}

// Send command
static void LCD_Command(uint8_t cmd)
{
    LCD_Send4Bits(cmd & 0xF0);
    LCD_Send4Bits((cmd << 4) & 0xF0);
    SysCtlDelay(2000);
}

// Send data
static void LCD_Data(uint8_t data)
{
    LCD_Send4Bits((data & 0xF0) | RS);
    LCD_Send4Bits(((data << 4) & 0xF0) | RS);
}

// Public APIs
void LCD_Init(void)
{
    SysCtlDelay(SysCtlClockGet() / 3 / 20); // ~50ms

    LCD_Send4Bits(0x30);
    SysCtlDelay(10000);
    LCD_Send4Bits(0x30);
    SysCtlDelay(10000);
    LCD_Send4Bits(0x30);
    SysCtlDelay(10000);
    LCD_Send4Bits(0x20); // 4-bit mode

    LCD_Command(0x28); // 4-bit, 2-line
    LCD_Command(0x0C); // Display ON
    LCD_Command(0x06); // Auto increment
    LCD_Clear();
}

void LCD_Clear(void)
{
    LCD_Command(0x01);
    SysCtlDelay(60000);
}

void LCD_SetCursor(uint8_t row, uint8_t col)
{
    uint8_t addr = (row == 0) ? 0x80 : 0xC0;
    LCD_Command(addr + col);
}

void LCD_PrintChar(char c)
{
    LCD_Data(c);
}

void LCD_PrintString(char *str)
{
    while(*str)
        LCD_PrintChar(*str++);
}

void LCD_PrintInt(int value)
{
    char buffer[12];             // enough for 32-bit integer
    int i = 0;

    if (value == 0) {
        LCD_PrintChar('0');
        return;
    }

    if (value < 0) {
        LCD_PrintChar('-');
        value = -value;
    }

    while (value > 0) {
        buffer[i++] = (value % 10) + '0';
        value /= 10;
    }

    // Print in correct order
    while (i > 0) {
        LCD_PrintChar(buffer[--i]);
    }
}


void LCD_BacklightOn(void)
{
    backlight = BL;
    LCD_I2C_Write(backlight);
}

void LCD_BacklightOff(void)
{
    backlight = 0x00;
    LCD_I2C_Write(backlight);
}
