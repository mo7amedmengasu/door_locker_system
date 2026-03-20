#ifndef POTENTIOMETER_H
#define POTENTIOMETER_H

#include <stdint.h>
#include <stdbool.h>

#define ADC_MAX_VALUE   4095UL
#define VREF_MV         3300UL



void POT_Init(void);
uint16_t POT_ReadRaw(void);
uint32_t POT_ReadMilliVolts(void);
uint8_t POT_ReadPercentage(void);
uint32_t POT_ReadMapped(uint32_t min, uint32_t max);

#endif
