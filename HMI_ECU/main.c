#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

#include "inc/hw_memmap.h"
#include "inc/hw_types.h"

#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/i2c.h"
#include "driverlib/adc.h"
#include "driverlib/interrupt.h"
#include "driverlib/pin_map.h"

#include "lcd1602_i2c.h"
#include "keypad.h"
#include "potentiometer.h"
#include "rgb_states.h"
#include "uart.h"
#include "uart_service.h"

/*Constants*/
#define PASSWORD_LEN        5
#define LOCKOUT_TIME_SEC    60
#define DEFAULT_TIMEOUT     10

#define CMD_STARTUP          '1'
#define CMD_ACK              '2'
#define CMD_NACK             '3'
#define CMD_OPEN_DOOR        '4'
#define CMD_SET_TIMEOUT      '5'
#define CMD_CANCEL           '6'
#define CMD_CHANGE_PASSWORD  '7'
#define CMD_PASSWORD         '8'


/*Globals -> this is temp and will be changed when integrating with control side*/
static char password[PASSWORD_LEN + 1] = "00000";
static char entered[PASSWORD_LEN + 1];
static uint8_t timeout_sec = DEFAULT_TIMEOUT;
uint8_t attempts = 0;

void SetTimeout(void);

/*helper functions*/
static void Sleep_ms(uint32_t ms)
{
    uint64_t cycles = ((uint64_t)SysCtlClockGet() * ms) / 3000ULL;
    while (cycles > 0x7FFFFFFF) {
        SysCtlDelay(0x7FFFFFFF);
        cycles -= 0x7FFFFFFF;
    }
    SysCtlDelay((uint32_t)cycles);
}

static char WaitKey(void)
{
    char k;

    while (1)
    {
        k = Keypad_GetKey();
        if (k != 0)
        {
            Sleep_ms(40);  // debounce
            while (Keypad_GetKey() != 0)
            {
                Sleep_ms(10);
            };  // wait for release
            return k;
        }
        Sleep_ms(10);
    }
}


/* UART ACK/NACK blocking wait */
static uint8_t WaitForAckNack(void)
{
    while (!messageReady);
    messageReady = 0;
    return rxBuffer[0];
}


void I2C1_Init(void)
{
    // 1. Enable the I2C1 peripheral
    SysCtlPeripheralEnable(SYSCTL_PERIPH_I2C1);

    // 2. Enable GPIO Port A (where I2C1 pins are located)
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);

    // 3. Wait for peripherals to be ready
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOA));
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_I2C1));

    // 4. Configure the Pin Muxing for PA6 (SCL) and PA7 (SDA)
    GPIOPinConfigure(GPIO_PA6_I2C1SCL);
    GPIOPinConfigure(GPIO_PA7_I2C1SDA);

    // 5. Set Pin Types
    GPIOPinTypeI2CSCL(GPIO_PORTA_BASE, GPIO_PIN_6);
    GPIOPinTypeI2C(GPIO_PORTA_BASE, GPIO_PIN_7);

    // 6. Initialize Master
    I2CMasterInitExpClk(I2C1_BASE, SysCtlClockGet(), false);
    I2CMasterEnable(I2C1_BASE);
}

char GetPassword(char *buf)
{
    LED_setState(LED_ENTER_PASSWORD);

    uint8_t i = 0;
    while (i < PASSWORD_LEN)
    {
        char k = WaitKey();

        if (k == '*')
        {
            return '*';          // CANCEL
        }

        if (k >= '0' && k <= '9')
        {
            buf[i++] = k;
            LCD_SetCursor(1, i - 1);
            LCD_PrintChar('*');
        }
    }

    buf[i] = '\0';
    return '#';                  // SUCCESS
}



void Lockout(void)
{
    LED_setState(LED_LOCKOUT_RED);

    for (int s = LOCKOUT_TIME_SEC; s > 0; s--)
    {
        LCD_Clear();
        LCD_SetCursor(0,0);
        LCD_PrintString("LOCKOUT ");
        LCD_PrintInt(s);            // print remaining seconds
        LCD_PrintString("s");

        LCD_SetCursor(1,0);
        LCD_PrintString("Too many tries");

        Sleep_ms(1000);            // wait 1 second
    }

    attempts = 0;
    LED_setState(LED_IDLE_BLUE);
}



void InitialPasswordSetup(void)
{
    for (;;)
    {
        LED_setState(LED_ENTER_PASSWORD);

        LCD_Clear();
        LCD_PrintString("Set Password:");
        LCD_SetCursor(1,0);
        GetPassword(entered);

        LCD_Clear();
        LCD_PrintString("Confirm:");
        LCD_SetCursor(1,0);
        GetPassword(password);

        if (strcmp(entered, password) == 0)
        {
            UART2_SendMessage(CMD_CHANGE_PASSWORD, (uint8_t*)password, PASSWORD_LEN);

            uint8_t resp = WaitForAckNack();
            if (resp == CMD_ACK)
            {
                LED_setState(LED_SUCCESS_GREEN);
                LCD_Clear();
                LCD_PrintString("Saved!");
                Sleep_ms(700);
                return;
            }
            else
            {
                LED_setState(LED_ERROR_RED);
            }
        }
        else
        {
            LED_setState(LED_ERROR_RED);
            LCD_Clear();
            LCD_PrintString("Mismatch!");
            Sleep_ms(700);
        }
    }
}



void OpenDoor(void)
{
    attempts = 0;

    while (attempts < 3)
    {
        LED_setState(LED_ENTER_PASSWORD);

        LCD_Clear();
        LCD_PrintString("Enter Pass:");
        LCD_SetCursor(1,0);
        GetPassword(entered);

        UART2_SendMessage(CMD_OPEN_DOOR, (uint8_t*)entered, PASSWORD_LEN);

        uint8_t resp = WaitForAckNack();

        if (resp == CMD_ACK)
        {
            LED_setState(LED_DOOR_OPENING);

            LCD_Clear();
            LCD_PrintString("Unlocking...");

            for (int t = timeout_sec; t > 0; t--)
            {
                LCD_SetCursor(1,0);
                LCD_PrintString("Close in: ");
                LCD_PrintInt(t);
                LCD_PrintString("s ");
                Sleep_ms(1000);
            }

            LCD_Clear();
            LCD_PrintString("Locking...");
            Sleep_ms(800);
            LED_setState(LED_SUCCESS_GREEN);
            return;
        }
        else
        {
            LED_setState(LED_WRONG_PASSWORD_BLINK);
            attempts++;

            LCD_Clear();
            LCD_PrintString("Wrong Pass!");
            Sleep_ms(700);

            if (attempts >= 3)
            {
                Lockout();
                return;
            }
        }
    }
}


void ChangePassword(void)
{
    attempts = 0;

    while (attempts < 3)
    {
        LED_setState(LED_ENTER_PASSWORD);

        LCD_Clear();
        LCD_PrintString("Old Password:");
        LCD_SetCursor(1,0);
        GetPassword(entered);

        UART2_SendMessage(CMD_PASSWORD, (uint8_t*)entered, PASSWORD_LEN);

        uint8_t resp = WaitForAckNack();

        if (resp == CMD_ACK)
        {
            InitialPasswordSetup();
            return;
        }
        else
        {
            LED_setState(LED_WRONG_PASSWORD_BLINK);
            attempts++;

            LCD_Clear();
            LCD_PrintString("Wrong!");
            Sleep_ms(700);

            if (attempts >= 3)
            {
                Lockout();
                return;
            }
        }
        
        
        char res = GetPassword(entered);
        if (res == '*')
        {
            UART2_SendMessage(CMD_CANCEL, NULL, 0);
            WaitForAckNack();

            LED_setState(LED_IDLE_BLUE);
            LCD_Clear();
            LCD_PrintString("Canceled");
            Sleep_ms(400);
            return;
        }
            
    }
}

void MainMenu(void)
{
    for (;;)
    {
        LED_setState(LED_IDLE_BLUE);

        LCD_Clear();
        LCD_SetCursor(0,0);
        LCD_PrintString("A:Open B:Chng");
        LCD_SetCursor(1,0);
        LCD_PrintString("C:Time");

        char k = WaitKey();

        if (k >= 'a' && k <= 'd')
        {
            k -= 32;
        };  // normalize to uppercase

        if (k=='A')
        {
            OpenDoor();
        }
        else if (k=='B')
        {
            ChangePassword();
        }
        else if (k=='C' )
        {
            SetTimeout();
        }
        else
        {
            LCD_Clear();
            LCD_PrintString("Invalid");
            Sleep_ms(300);
        }
    }
}

void SetTimeout(void)
{
    LED_setState(LED_ADJUST_TIMEOUT);

    LCD_Clear();
    LCD_PrintString("Adjust Timeout");
    Sleep_ms(300);

    while (1)
    {
        uint32_t percent = POT_ReadPercentage();
        uint8_t new_t = 5 + (percent * 25 / 100);

        LCD_SetCursor(1,0);
        LCD_PrintString("Time:");
        LCD_PrintInt(new_t);
        LCD_PrintString("s   ");

        char k = Keypad_GetKey();
        if (k != 0)
        {
            char key = WaitKey();

            if (key == '#')
            {
                /* Step 1: send timeout first */
                UART2_SendMessage(CMD_SET_TIMEOUT, &new_t, 1);
                if (WaitForAckNack() != CMD_ACK)
                    continue;

                /* Step 2: request password */
                LCD_Clear();
                LCD_PrintString("Re-enter Pass:");
                LCD_SetCursor(1,0);
                GetPassword(entered);

                UART2_SendMessage(CMD_PASSWORD,
                                  (uint8_t*)entered,
                                  PASSWORD_LEN);

                uint8_t resp = WaitForAckNack();

                if (resp == CMD_ACK)
                {
                    timeout_sec = new_t;
                    LED_setState(LED_SUCCESS_GREEN);
                    LCD_Clear();
                    LCD_PrintString("Saved!");
                    Sleep_ms(700);
                    return;
                }
                else
                {
                    LED_setState(LED_WRONG_PASSWORD_BLINK);
                    LCD_Clear();
                    LCD_PrintString("Wrong!");
                    Sleep_ms(700);
                }
            }

            else if (key == '*')
            {
                UART2_SendMessage(CMD_CANCEL, NULL, 0);
                //WaitForAckNack();

                LED_setState(LED_IDLE_BLUE);
                LCD_Clear();
                LCD_PrintString("Canceled");
                Sleep_ms(400);

                //MainMenu();   // <-- THIS WAS MISSING
                return;
            }

        }

        Sleep_ms(120);
    }
}









int main(void)
{
    SysCtlClockSet(SYSCTL_SYSDIV_1 | SYSCTL_USE_OSC |
                   SYSCTL_OSC_MAIN | SYSCTL_XTAL_16MHZ);

    IntMasterEnable();

    UART2_Init(); 
    UART_Init();
    
    
    I2C1_Init();
    LCD_Init();
    RGB_Init();
    POT_Init();
    Keypad_Init();

    
    // startup message (0x01)
    UART2_SendMessage(CMD_STARTUP, NULL, 0);

    uint8_t resp = WaitForAckNack();
    if (resp == CMD_NACK)
        InitialPasswordSetup();

    LED_setState(LED_IDLE_BLUE);
    LCD_Clear();
    LCD_PrintString("System Ready");
    Sleep_ms(600);

    MainMenu();
    while (1) {
        Sleep_ms(1000);
    };
}
