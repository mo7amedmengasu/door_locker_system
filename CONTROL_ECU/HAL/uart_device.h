#ifndef UART_DEVICE_H
#define UART_DEVICE_H

#include "../config.h"

// --- Constants from Reference ---
#define RX_BUFFER_SIZE 16
#define PROTO_END      0xFF

// --- Global Variables (Volatile for ISR) ---
extern volatile uint8_t rxBuffer[RX_BUFFER_SIZE];
extern volatile uint8_t rxIndex;
extern volatile uint8_t messageReady;

// --- Functions ---
void UART2_Init(void); // Changed to UART2
void UART2_SendMessage(uint8_t cmd, uint8_t *data, uint8_t len);
void UART2_Handler(void);

#endif