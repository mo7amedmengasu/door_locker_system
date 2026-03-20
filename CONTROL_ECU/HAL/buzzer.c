#include "buzzer.h"

void Buzzer_Init(void) {
    SysCtlPeripheralEnable(BUZZER_PERIPH);
    while(!SysCtlPeripheralReady(BUZZER_PERIPH));
    GPIOPinTypeGPIOOutput(BUZZER_PORT, BUZZER_PIN);
    Buzzer_Off();
}
void Buzzer_On(void) { GPIOPinWrite(BUZZER_PORT, BUZZER_PIN, BUZZER_PIN); }
void Buzzer_Off(void) { GPIOPinWrite(BUZZER_PORT, BUZZER_PIN, 0); }