/******************************************************************************
 * File: potentiometer.c  (TivaWare Version)
 * Description: Potentiometer driver using ADC0, SS3, AIN0 (PE3)
 ******************************************************************************/

#include <stdint.h>
#include <stdbool.h>


#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/adc.h"


#include "potentiometer.h"

#define ADC_MAX_VALUE   4095UL    // 12-bit ADC
#define VREF_MV         3300UL    // 3.3V reference

/***************************************************************************
 * POT_Init() – initialize ADC0 SS3 on PE3 (AIN0)
 ***************************************************************************/
void POT_Init(void)
{
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_ADC0);

    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOE));
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_ADC0));

    GPIOPinTypeADC(GPIO_PORTE_BASE, GPIO_PIN_3);

    ADCSequenceDisable(ADC0_BASE, 3);
    ADCSequenceConfigure(ADC0_BASE, 3, ADC_TRIGGER_PROCESSOR, 0);
    ADCSequenceStepConfigure(ADC0_BASE, 3, 0,
                             ADC_CTL_CH0 | ADC_CTL_IE | ADC_CTL_END);

    ADCSequenceEnable(ADC0_BASE, 3);
    ADCIntEnable(ADC0_BASE, 3);
}



/***************************************************************************
 * POT_ReadRaw() – returns 12-bit ADC value
 ***************************************************************************/
uint16_t POT_ReadRaw(void)
{
    uint32_t adcValue;

    // Trigger ADC conversion
    ADCProcessorTrigger(ADC0_BASE, 3);

    // Wait for conversion to finish
    while (!ADCIntStatus(ADC0_BASE, 3, false));

    // Clear interrupt flag
    ADCIntClear(ADC0_BASE, 3);

    // Read the value
    ADCSequenceDataGet(ADC0_BASE, 3, &adcValue);

    return (uint16_t)adcValue;
}

/***************************************************************************
 * POT_ReadMilliVolts() – convert ADC value to mV
 ***************************************************************************/
uint32_t POT_ReadMilliVolts(void)
{
    uint32_t raw = POT_ReadRaw();
    // mv = raw * (3300 / 4095)
    return (raw * VREF_MV) / ADC_MAX_VALUE;
}

/***************************************************************************
 * POT_ReadPercentage() – convert to 0–100%
 ***************************************************************************/
uint8_t POT_ReadPercentage(void)
{
    uint32_t raw = POT_ReadRaw();
    return (uint8_t)((raw * 100UL) / ADC_MAX_VALUE);
}

/***************************************************************************
 * POT_ReadMapped() – map ADC to custom range
 ***************************************************************************/
uint32_t POT_ReadMapped(uint32_t min, uint32_t max)
{
    uint32_t raw = POT_ReadRaw();
    return min + ((raw * (max - min)) / ADC_MAX_VALUE);
}
