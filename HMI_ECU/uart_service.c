#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/uart.h"
#include "driverlib/pin_map.h"
#include "uart_service.h"

void UART_Init(void) {
    // 1. Enable UART0 and Port A
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);

    // 2. Wait for Port A to be ready (Critical Safety Step)
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOA));

    // 3. Configure Pins for UART Mode (Muxing)
    // This tells the chip: Connect PA0 to UART0 Rx, PA1 to UART0 Tx
    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);
    
    // 4. Set Pin Types
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);

    // 5. UART Clock Configuration
    // 9600 Baud, 8 Bits, 1 Stop Bit, No Parity
    UARTConfigSetExpClk(UART0_BASE, SysCtlClockGet(), 9600,
                        (UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE));
                        
    // 6. Enable the UART
    UARTEnable(UART0_BASE);
}

void UART_SendByte(uint8_t data) {
    UARTCharPut(UART0_BASE, data);
}

uint8_t UART_ReceiveByte(void) {
    // This waits (blocks) until a character arrives from the PC
    return (uint8_t)UARTCharGet(UART0_BASE);
}

char NibbleToHex(uint8_t n) {
    return (n < 10) ? ('0' + n) : ('A' + (n - 10));
}

void UART_PrintString(char *str) {
    while(*str) {
        UART_SendByte(*str++);
    }
}

void UART_PrintHex(uint8_t num) {
    UART_SendByte(NibbleToHex((num >> 4) & 0x0F)); // High nibble
    UART_SendByte(NibbleToHex(num & 0x0F));        // Low nibble
    UART_SendByte(' '); // Add space for readability
}