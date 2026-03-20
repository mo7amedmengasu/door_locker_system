#include <stdint.h>
#include <stdbool.h>
#include <hw_memmap.h>
#include <hw_gpio.h>
#include <hw_ints.h>
#include <sysctl.h>
#include <gpio.h>
#include <pin_map.h>
#include <uart.h>
#include <interrupt.h>
#include <hw_types.h>
#include <hw_gpio.h>
//#include <cpu.h>



#define DOOR_PORT GPIO_PORTF_BASE
#define DOOR_PIN  GPIO_PIN_1
#define BUZZER_PIN GPIO_PIN_2
#define GREEN_LED  GPIO_PIN_3
#define RED_LED    GPIO_PIN_4
#define RX_BUFFER_SIZE 16
#define PROTO_END  0xFF


volatile uint8_t rxBuffer[RX_BUFFER_SIZE];
volatile uint8_t rxIndex = 0;
volatile uint8_t messageReady = 0;


void UART2_Handler(void)
{
    uint32_t status = UARTIntStatus(UART2_BASE, true);
    UARTIntClear(UART2_BASE, status);

    while(UARTCharsAvail(UART2_BASE))
    {
        uint8_t byte = UARTCharGetNonBlocking(UART2_BASE);

        if(byte == PROTO_END)
        {
            messageReady = 1;
            rxIndex = 0;
        }
        else
        {
            if(rxIndex < RX_BUFFER_SIZE)
            {
                rxBuffer[rxIndex++] = byte;
            }
        }
    }
}




void UART2_Init(void)
{
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART2);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOD);

    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_UART2));
    
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOD));

    
    HWREG(GPIO_PORTD_BASE + GPIO_O_LOCK) = GPIO_LOCK_KEY;
    HWREG(GPIO_PORTD_BASE + GPIO_O_CR) |= GPIO_PIN_7;
    HWREG(GPIO_PORTD_BASE + GPIO_O_LOCK) = 0;

    
    GPIOPinConfigure(0x00031801);   //GPIO_PD6_U2RX
    GPIOPinConfigure(0x00031C01);  //GPIO_PD7_U2TX

    GPIOPinTypeUART(GPIO_PORTD_BASE, GPIO_PIN_6 | GPIO_PIN_7);

    UARTConfigSetExpClk(UART2_BASE,
                        SysCtlClockGet(),
                        115200,
                        UART_CONFIG_WLEN_8 |
                        UART_CONFIG_STOP_ONE |
                        UART_CONFIG_PAR_NONE);

    UARTIntEnable(UART2_BASE, UART_INT_RX | UART_INT_RT);
    UARTIntRegister(UART2_BASE, UART2_Handler);
    IntEnable(INT_UART2_TM4C123);
    IntMasterEnable();
}



void UART2_SendMessage(uint8_t cmd, uint8_t *data, uint8_t len)
{
    UARTCharPut(UART2_BASE, cmd);

    for(uint8_t i = 0; i < len; i++)
    {
        UARTCharPut(UART2_BASE, data[i]);
    }

    UARTCharPut(UART2_BASE, PROTO_END);
}