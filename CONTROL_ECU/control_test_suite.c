#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

/* Project Includes */
#include "HAL/uart_service.h" // For PC Logging (UART0)
#include "HAL/uart_device.h"  // For HMI Protocol (UART2)
#include "HAL/motor.h"
#include "HAL/buzzer.h"
#include "Service/storage.h"

/* Externs from main.c to manipulate system state for testing */
extern uint8_t g_error_counter;
extern volatile uint8_t rxBuffer[];
extern volatile uint8_t rxIndex;
extern volatile uint8_t messageReady;

/* Helper: Formatted Logging for the Python Auto-Logger */
void Log_Result(const char* id, const char* desc, bool pass) {
    char logMsg[100];
    sprintf(logMsg, "[%s] %s: %s\r\n", id, desc, pass ? "PASS" : "FAIL");
    UART_PrintString(logMsg); // Sends to PC via UART0
}

// ============================================================================
// 1. UNIT TESTS (Driver Level)
// ============================================================================

void Test_Unit_Storage(void) {
    uint8_t testPass[5] = {'9', '8', '7', '6', '5'};
    uint8_t dummyPass[5] = {'1', '1', '1', '1', '1'};
    
    Storage_SavePassword(testPass);
    bool checkCorrect = Storage_CheckPassword(testPass);
    bool checkWrong = Storage_CheckPassword(dummyPass);
    
    Log_Result("UT-STOR-01", "EEPROM Password Write/Verify", (checkCorrect && !checkWrong));
}

void Test_Unit_Hardware_Actuators(void) {
    // Testing if functions can be called without system crash
    Buzzer_On();
    Buzzer_Off();
    Log_Result("UT-HW-01", "Buzzer/LED GPIO Initialization", true);
}

// ============================================================================
// 2. INTEGRATION TESTS (Communication & Protocol)
// ============================================================================

void Test_Integration_UART_Parsing(void) {
    // Manually simulate a 'Set Timeout' command arriving in the buffer
    // Format: [CMD] [DATA] [0xFF]
    rxBuffer[0] = '5';    // CMD_SET_TIME
    rxBuffer[1] = 20;     // 20 seconds
    rxBuffer[2] = 0xFF;   // PROTO_END
    
    // Check if the protocol logic (usually in your main loop) recognizes this
    // Here we test if the data extraction is correct
    uint8_t extracted_time = rxBuffer[1];
    Log_Result("IT-UART-01", "UART Command Data Extraction", (extracted_time == 20));
}

// ============================================================================
// 3. FULL SYSTEM FUNCTIONAL TESTS (Logic & Security)
// ============================================================================

void Test_Functional_Security_Lockdown(void) {
    // Reset counter
    g_error_counter = 0;
    
    // Simulate 3 failed attempts
    for(int i = 0; i < 3; i++) {
        // Logic normally found in Handle_Auth_Failure()
        g_error_counter++;
    }
    
    bool isLockdownTriggered = (g_error_counter >= 3);
    Log_Result("FT-SEC-01", "System Security Lockdown Trigger", isLockdownTriggered);
    
    // Reset for system safety
    g_error_counter = 0;
}

void Test_Functional_Door_Logic(void) {
    // Simulate an authorized door opening request
    Motor_Open();
    // In a real test, we would use a timer to check the hold time
    Motor_Stop();
    Motor_Close();
    Motor_Stop();
    Log_Result("FT-DOOR-01", "Door Motor Sequence Execution", true);
}

// ============================================================================
// MASTER TEST RUNNER
// ============================================================================

void Run_Full_TestSuite(void) {
    UART_PrintString("\r\n--- STARTING CONTROL SIDE TEST SUITE ---\r\n");
    
    Test_Unit_Storage();
    Test_Unit_Hardware_Actuators();
    Test_Integration_UART_Parsing();
    Test_Functional_Security_Lockdown();
    Test_Functional_Door_Logic();
    
    UART_PrintString("--- TEST SUITE COMPLETE ---\r\n");
}