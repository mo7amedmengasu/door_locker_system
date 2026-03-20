#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/pwm.h"
#include "driverlib/pin_map.h"
#include "driverlib/timer.h"
#include "driverlib/uart.h"
#include "driverlib/eeprom.h"

// --- Hardware Mappings ---
#define MOTOR_PORT_BASE     GPIO_PORTF_BASE
#define MOTOR_PIN_IN1       GPIO_PIN_2 
#define MOTOR_PIN_IN2       GPIO_PIN_3 

#define PWM_BASE            PWM1_BASE
#define PWM_GEN             PWM_GEN_3

// FIXED: Renamed macros to avoid conflict with TivaWare
#define DOOR_PWM_OUT_1_BIT  PWM_OUT_6_BIT 
#define DOOR_PWM_OUT_2_BIT  PWM_OUT_7_BIT 
#define DOOR_PWM_OUT_1      PWM_OUT_6
#define DOOR_PWM_OUT_2      PWM_OUT_7

// Simulation UART (USB Cable - UART0)
#define UART_PERIPH         SYSCTL_PERIPH_UART0
#define UART_GPIO_PERIPH    SYSCTL_PERIPH_GPIOA
#define UART_BASE           UART0_BASE
#define UART_PORT           GPIO_PORTD_BASE
#define UART_RX_PIN         GPIO_PIN_6
#define UART_TX_PIN         GPIO_PIN_7

// Peripherals
#define LED_PERIPH          SYSCTL_PERIPH_GPIOA
#define LED_PORT            GPIO_PORTA_BASE
#define LED_PIN             GPIO_PIN_3 

#define BUZZER_PERIPH       SYSCTL_PERIPH_GPIOA
#define BUZZER_PORT         GPIO_PORTA_BASE
#define BUZZER_PIN          GPIO_PIN_2 

#define MOTOR_SPEED         3000

#endif