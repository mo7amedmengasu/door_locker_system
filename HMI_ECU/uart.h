#ifndef UART_H
#define UART_H

#include <stdint.h>
#include <stdbool.h>

/* ===================== GPIO DEFINITIONS ===================== */
#define DOOR_PORT      GPIO_PORTF_BASE
#define DOOR_PIN       GPIO_PIN_1
#define BUZZER_PIN     GPIO_PIN_2
#define GREEN_LED      GPIO_PIN_3
#define RED_LED        GPIO_PIN_4

/* ===================== UART PROTOCOL ===================== */
#define RX_BUFFER_SIZE 16
#define PROTO_END      0xFF

/* ===================== GLOBAL VARIABLES ===================== */
extern volatile uint8_t rxBuffer[RX_BUFFER_SIZE];
extern volatile uint8_t rxIndex;
extern volatile uint8_t messageReady;

/* ===================== PASSWORD ===================== */
/* UART2 Driver */
void UART2_Init(void);
void UART2_SendMessage(uint8_t cmd, uint8_t *data, uint8_t len);

/* UART2 ISR */
void UART2_Handler(void);

#endif /* UART2_PROTOCOL_H */
