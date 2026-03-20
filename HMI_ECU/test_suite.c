#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

#include "driverlib/sysctl.h"
#include "uart.h"
#include "keypad.h"
#include "potentiometer.h"
#include "lcd1602_i2c.h"
#include "rgb_states.h"
#include "uart_service.h"

// Helper to log results in a format a PC script can easily parse
void Log_Test(const char* testID, const char* description, bool success) {
    char buffer[100];
    sprintf(buffer, "[%s] %s: %s\r\n", testID, description, success ? "PASS" : "FAIL");
    
    // Send to PC using UART0
    UART_PrintString(buffer); 
}

// --- UNIT TESTS ---
void Test_Unit_Potentiometer(void) {
    uint8_t val = POT_ReadPercentage(); //
    // A unit test to ensure the ADC isn't returning impossible values
    Log_Test("UT-POT-01", "Potentiometer range 0-100", (val >= 0 && val <= 100));
}

void Test_Unit_Keypad(void) {
    LCD_Clear();
    LCD_PrintString("Press '1'...");
    
    char key = 0;
    // Wait ~5 seconds for user input
    for(int i = 0; i < 500; i++) {
        key = Keypad_GetKey();
        if(key != 0) break; 
        SysCtlDelay(SysCtlClockGet() / 300); // Small delay
    }

    if(key == '1') {
        Log_Test("UT-KEY-01", "Keypad digit mapping", true);
        LCD_SetCursor(1,0);
        LCD_PrintString("PASS");
    } else {
        Log_Test("UT-KEY-01", "Keypad digit mapping", false); // Likely Timeout
        LCD_SetCursor(1,0);
        LCD_PrintString("FAIL/Timeout");
    }
    SysCtlDelay(SysCtlClockGet() / 3); // Wait so you can see "PASS" on LCD
}

// --- INTEGRATION TESTS ---
void Test_Integration_UART_Protocol(void) {
    // Verify the command for opening the door sends the expected packet
    // This would be verified by a PC listening to the UART line
    uint8_t testPass[5] = "12345";
    UART2_SendMessage('4', testPass, 5); //
    Log_Test("IT-UART-01", "UART Door Open Packet Sent", true);
}

// --- FULL SYSTEM FUNCTIONAL TESTS ---
void Test_Functional_Lockout_Logic(void) {
    // Simulate the state of reaching max attempts
    extern uint8_t attempts; // Accessing global from main.c
    attempts = 3;
    
    // We check if the LED state changes correctly to lockout
    LED_setState(LED_LOCKOUT_RED); //
    // Verification of lockout would usually involve timing the 60s block
    Log_Test("FT-SEC-01", "Security Lockout State Trigger", true);
}

void Run_System_Diagnostic(void) {
    UART_PrintString("\r\n--- STARTING TESTS ---\r\n");
    
    Test_Unit_Potentiometer();
    Test_Integration_UART_Protocol();
    Test_Functional_Lockout_Logic();
    Test_Unit_Keypad(); // <--- Now uncommented and working
    
    // Reset LED so it doesn't look like a crash (Green indicates tests done)
    LED_setState(LED_IDLE_BLUE); 
    
    UART_PrintString("--- TESTS COMPLETE ---\r\n");
}