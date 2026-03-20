#include "motor.h"

void Motor_Init(void) {
    SysCtlPeripheralEnable(SYSCTL_PERIPH_PWM1);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    
    // This line works now because we added PART_TM4C123GH6PM
    GPIOPinConfigure(GPIO_PF2_M1PWM6);
    GPIOPinConfigure(GPIO_PF3_M1PWM7);
    GPIOPinTypePWM(MOTOR_PORT_BASE, MOTOR_PIN_IN1 | MOTOR_PIN_IN2);
    
    SysCtlPWMClockSet(SYSCTL_PWMDIV_64); 
    PWMGenConfigure(PWM_BASE, PWM_GEN, PWM_GEN_MODE_DOWN);
    PWMGenPeriodSet(PWM_BASE, PWM_GEN, 12500); 
    
    PWMGenEnable(PWM_BASE, PWM_GEN);
    Motor_Stop();
}

void Motor_Open(void) {
    // Disable Reverse Pin (IN2)
    PWMOutputState(PWM_BASE, DOOR_PWM_OUT_2_BIT, false);
    
    // Enable Forward Pin (IN1) with speed
    PWMPulseWidthSet(PWM_BASE, DOOR_PWM_OUT_1, MOTOR_SPEED);
    PWMOutputState(PWM_BASE, DOOR_PWM_OUT_1_BIT, true);
}

void Motor_Close(void) {
    // Disable Forward Pin (IN1)
    PWMOutputState(PWM_BASE, DOOR_PWM_OUT_1_BIT, false);
    
    // Enable Reverse Pin (IN2) with speed
    PWMPulseWidthSet(PWM_BASE, DOOR_PWM_OUT_2, MOTOR_SPEED);
    PWMOutputState(PWM_BASE, DOOR_PWM_OUT_2_BIT, true);
}

void Motor_Stop(void) {
    PWMOutputState(PWM_BASE, DOOR_PWM_OUT_1_BIT | DOOR_PWM_OUT_2_BIT, false);
}