#include "config.h"
#include "HAL/motor.h"
#include "HAL/buzzer.h"
#include "HAL/uart_service.h" // UART0 (PC Debug)
#include "HAL/uart_device.h"  // UART2 (Protocol)
#include "Service/storage.h"

// Prototypes for Test Suite

void Log_Result(const char* id, const char* desc, bool pass);
void Test_Unit_Storage(void);
void Test_Unit_Hardware_Actuators(void);
void Test_Integration_UART_Parsing(void);
void Test_Functional_Security_Lockdown(void);
void Test_Functional_Door_Logic(void);
void Run_Full_TestSuite(void);


// --- Protocol Constants ---
// Commands (ASCII '1'-'8')
#define CMD_CHECK_EXIST '1'
#define SIGNAL_ACK      '2' // Also defined as the ACK we send
#define SIGNAL_NACK     '3' // Also defined as the NACK we send
#define CMD_OPEN_DOOR   '4'
#define CMD_SET_TIME    '5'
#define SIGNAL_USR_NACK '6'
#define CMD_CHANGE_PASS '7'
#define CMD_CHECK_PASS  '8'

// Responses
#define ACK  '2'
#define NACK '3'

// Internal States for Multi-step commands
typedef enum {
    STATE_IDLE,
    STATE_WAIT_AUTH_FOR_TIME, // Received CMD 5, waiting for CMD 8
    STATE_WAIT_AUTH_FOR_PASS,  // Received CMD 7, waiting for CMD 8
    STATE_SETUP,
    STATE_AUTH
} SystemState_t;

// --- Global Variables ---
uint8_t g_error_counter = 0;
SystemState_t g_state = STATE_IDLE;

// Temporary storage for pending updates
uint8_t g_pending_time = 0;
uint8_t g_pending_pass[5];

// --- Helper Functions ---
void Send_ACK(void) {
    UART2_SendMessage(ACK, 0, 0); // Send '2'
}

void Send_NACK(void) {
    UART2_SendMessage(NACK, 0, 0); // Send '3'
}

void Security_Lockdown(void) {
    // Send NACK first so user knows they failed
    Send_NACK(); 
    
    // Trigger Alarm (Buzzer + LED) for 10 seconds
    for(int i=0; i<20; i++) { // 20 * 0.5s = 10s
        Buzzer_On();
        SysCtlDelay(SysCtlClockGet() / 6); // Blink fast
        Buzzer_Off();
        SysCtlDelay(SysCtlClockGet() / 6);
    }
    
    // Reset counter after punishment
    g_error_counter = 0;
}

void Handle_Auth_Failure(void) {
    g_error_counter++;
    if(g_error_counter >= 3) {
        Security_Lockdown();
    } else {
        Send_NACK();
    }
    // Reset pending states on failure
    g_state = STATE_IDLE;
}

int main(void) {
    // 1. Hardware Setup
    SysCtlClockSet(SYSCTL_SYSDIV_5 | SYSCTL_USE_PLL | SYSCTL_OSC_MAIN | SYSCTL_XTAL_16MHZ);
    Motor_Init();
    Buzzer_Init();
    Storage_Init();
    UART2_Init(); // Protocol UART
    UART_Init();
    
    UART_SendByte('A');
    
    SysCtlDelay(SysCtlClockGet() / 10); // Wait 0.1s for HMI to boot/stabilize
    rxIndex = 0; 
    messageReady = 0;
    
    // Run_Full_TestSuite();
    // 2. Main Loop
    while(1) {
        if(messageReady) {
            // --- LOGGING START ---
            UART_PrintString("RX: [");
            // Log the whole buffer (Cmd + Data)
            for(uint8_t i = 0; i < rxIndex; i++) {
                UART_PrintHex(rxBuffer[i]);
            }
            UART_PrintString("]\r\n");
            // --- LOGGING END ---        

             uint8_t cmd_index = 0;
    
            // Keep increasing the index as long as we see zeros 
            // AND we haven't reached the end of the buffer.
            while (rxBuffer[cmd_index] == 0x00 && cmd_index < rxIndex) {
                cmd_index++;
            }
            
            // Safety: If the whole buffer was zeros, do nothing
            if (cmd_index >= rxIndex) {
                messageReady = 0;
                rxIndex = 0;
                continue; 
            }

            uint8_t cmd = rxBuffer[cmd_index];
            uint8_t *payload = (uint8_t*)&rxBuffer[cmd_index + 1]; 
            // -----------------------------
            

            switch(cmd) {
                
                // --- 1: Check if Password Exists ---
                case CMD_CHECK_EXIST:
                    UART_SendByte('C');
                    
                    Send_NACK(); // No, empty
                    g_state = STATE_SETUP;
                    
                    break;

                // --- 2: Positive ACK Signal (Incoming) ---
                case SIGNAL_ACK:
                    // Received an ACK from user. No action required.
                    break;

                // --- 3: Negative ACK Signal (Incoming) ---
                case SIGNAL_NACK:
                    // Received a NACK from user.
                    g_state = STATE_IDLE; // Reset any pending states safety
                    break;

                // --- 4: Open Door (Password + Action) ---
                case CMD_OPEN_DOOR:
                    // Payload: 5 Bytes Password
                    if(Storage_CheckPassword(payload)) {
                        // Success
                        g_error_counter = 0;
                        Send_ACK();
                        
                        // Perform Door Cycle
                        uint32_t hold_time = Storage_ReadHoldTime();
                        Motor_Open();
                        SysCtlDelay(SysCtlClockGet()/3); // Turn time ~1s
                        Motor_Stop();
                        
                        // Hold
                        SysCtlDelay((SysCtlClockGet()/3) * hold_time);
                        
                        // Close
                        Motor_Close();
                        SysCtlDelay(SysCtlClockGet()/3);
                        Motor_Stop();
                        
                    } else {
                        Handle_Auth_Failure();
                    }
                    break;

                // --- 5: Timeout Change (Wait for CMD 8) ---
                case CMD_SET_TIME:
                    // Payload: 1 Byte (New Time)
                    g_pending_time = payload[0];
                    g_state = STATE_WAIT_AUTH_FOR_TIME; 
                    Send_ACK(); // Acknowledge receipt, waiting for auth
                    break;

                // --- 6: User NACK ---
                case SIGNAL_USR_NACK:
                    // Treat same as Signal 3, reset state
                    g_state = STATE_IDLE;
                    break;

                // --- 7: Change Password (Wait for CMD 8) ---
                case CMD_CHANGE_PASS:
                    // Payload: 5 Bytes (New Password)
                    for(int i=0; i<5; i++) g_pending_pass[i] = payload[i];
                    
                    if(g_state == STATE_SETUP){
                      Storage_SavePassword(g_pending_pass);
                      Storage_SaveHoldTime((uint32_t)9);
                      g_state = STATE_IDLE;
                    }else if (g_state == STATE_AUTH) {
                      Storage_SavePassword(g_pending_pass);
                    } else{
                      g_state = STATE_WAIT_AUTH_FOR_PASS;
                    }
                    Send_ACK(); // Acknowledge receipt, waiting for auth
                    break;

                // --- 8: Check Password (And Apply Pending Actions) ---
                case CMD_CHECK_PASS:
                    // Payload: 5 Bytes (Current Password)
                    if(Storage_CheckPassword(payload)) {
                        // Success - Check if we need to apply pending updates
                        g_error_counter = 0;
                        
                        if(g_state == STATE_WAIT_AUTH_FOR_TIME) {
                            Storage_SaveHoldTime((uint32_t)g_pending_time);
                        }
                        else if(g_state == STATE_WAIT_AUTH_FOR_PASS) {
                            Storage_SavePassword(g_pending_pass);
                        } else if(g_state == STATE_IDLE) {
                          g_state = STATE_AUTH;
                        } else{
                          g_state = STATE_IDLE;                     
                        }
                        
                        
                        Send_ACK();
                        
                    } else {
                        Handle_Auth_Failure();
                    }
                    break;

                default:
                    // Unknown command
                    break;
            }

            // Clear Flag
            messageReady = 0;
            rxIndex = 0;
        }
    }
}