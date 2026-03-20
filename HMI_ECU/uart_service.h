#ifndef UART_SERVICE_H
#define UART_SERVICE_H

#include <stdint.h>
#include <stdbool.h>

void UART_Init(void);
void UART_SendByte(uint8_t data);
uint8_t UART_ReceiveByte(void);
void UART_PrintString(char *str);
void UART_PrintHex(uint8_t num);

#endif