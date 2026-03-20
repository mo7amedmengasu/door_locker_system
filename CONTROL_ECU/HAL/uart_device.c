#include "uart_device.h"
#include "driverlib/uart.h"
#include "driverlib/interrupt.h"
#include "driverlib/pin_map.h" 
#include "inc/hw_gpio.h"
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "inc/hw_ints.h"

// --- Global Variables ---
volatile uint8_t rxBuffer[RX_BUFFER_SIZE];
volatile uint8_t rxIndex = 0;
volatile uint8_t messageReady = 0;


// --- Initialization ---
void UART2_Init(void) {
    // 1. Enable Peripherals
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART2);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOD);

    // Wait for Port D to be ready
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_UART2)); 
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOD));
    
    // 2. UNLOCK PD7 (CRITICAL STEP)
    // PD7 is locked by default (NMI). We must unlock it to use as UART TX.
    HWREG(GPIO_PORTD_BASE + GPIO_O_LOCK) = GPIO_LOCK_KEY;
    HWREG(GPIO_PORTD_BASE + GPIO_O_CR) |= GPIO_PIN_7;
    HWREG(GPIO_PORTD_BASE + GPIO_O_LOCK) = 0;

    // 3. Configure Pins (PD6=RX, PD7=TX)
    // We use the Macros instead of raw hex for safety, but it results in the same values.
    GPIOPinConfigure(GPIO_PD6_U2RX);
    GPIOPinConfigure(GPIO_PD7_U2TX);
    GPIOPinTypeUART(GPIO_PORTD_BASE, GPIO_PIN_6 | GPIO_PIN_7);

    // 4. Configure UART (115200, 8-N-1)
    UARTConfigSetExpClk(UART2_BASE, SysCtlClockGet(), 115200,
                        (UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE));

    // 5. Enable Interrupts
    UARTIntEnable(UART2_BASE, UART_INT_RX | UART_INT_RT);
    UARTIntRegister(UART2_BASE, UART2_Handler);
    IntEnable(INT_UART2);
    IntMasterEnable(); // Global Interrupt Enable

    // 6. Enable UART
    UARTEnable(UART2_BASE);
}

// --- Send Message ---
// Format: [CMD] [DATA...] [0xFF]
void UART2_SendMessage(uint8_t cmd, uint8_t *data, uint8_t len) {
  
    // --- LOGGING START ---
    UART_PrintString("TX: [");
    UART_PrintHex(cmd);         // Log Command
    for(uint8_t i = 0; i < len; i++) {
        UART_PrintHex(data[i]); // Log Data
    }
    UART_PrintString("] END\r\n");
    // --- LOGGING END ---
    
    UARTCharPut(UART2_BASE, cmd);

    for(uint8_t i = 0; i < len; i++) {
        UARTCharPut(UART2_BASE, data[i]);
    }

    UARTCharPut(UART2_BASE, PROTO_END);
}

// --- Interrupt Handler ---
void UART2_Handler(void) {
    uint32_t status = UARTIntStatus(UART2_BASE, true);
    UARTIntClear(UART2_BASE, status);

    while(UARTCharsAvail(UART2_BASE)) {
        uint8_t byte = UARTCharGetNonBlocking(UART2_BASE);

        // Check for Protocol End (0xFF)
        if(byte == PROTO_END) {
            messageReady = 1;
            // rxIndex = 0; // Reset for next message
        } 
        else {
            // Store byte if buffer isn't full
            if(rxIndex < RX_BUFFER_SIZE) {
                rxBuffer[rxIndex++] = byte;
            }
        }
    }
}