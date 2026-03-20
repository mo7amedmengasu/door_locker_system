#include <stdint.h>
#include <stdbool.h>

#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "keypad.h"

// Key mapping
static const char keypad_codes[4][4] = {
    {'1','2','3','A'},
    {'4','5','6','B'},
    {'7','8','9','C'},
    {'*','0','#','D'}
};

/* Row pins ? PA2�PA5  
   Col pins ? PC4�PC7  */

static const uint8_t row_pins[4] = {GPIO_PIN_2, GPIO_PIN_3, GPIO_PIN_4, GPIO_PIN_5};
static const uint8_t col_pins[4] = {GPIO_PIN_4, GPIO_PIN_5, GPIO_PIN_6, GPIO_PIN_7};


/******************************************************************************
 * Keypad_Init()
 * - Rows: inputs w/ pull-ups (active low)
 * - Columns: outputs, driven HIGH
 ******************************************************************************/
void Keypad_Init(void)
{
    // Enable GPIOA (rows) and GPIOC (columns)
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOC);

    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOA));
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOC));

    // Configure ROWS (PA2�PA5) as inputs with pull-ups
    GPIOPinTypeGPIOInput(GPIO_PORTA_BASE, row_pins[0] | row_pins[1] | row_pins[2] | row_pins[3]);
    GPIOPadConfigSet(GPIO_PORTA_BASE,
                     row_pins[0] | row_pins[1] | row_pins[2] | row_pins[3],
                     GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);

    // Configure COLUMNS (PC4�PC7) as outputs
    GPIOPinTypeGPIOOutput(GPIO_PORTC_BASE,
                          col_pins[0] | col_pins[1] | col_pins[2] | col_pins[3]);

    // Set all columns HIGH (inactive)
    GPIOPinWrite(GPIO_PORTC_BASE,
                 col_pins[0] | col_pins[1] | col_pins[2] | col_pins[3],
                 col_pins[0] | col_pins[1] | col_pins[2] | col_pins[3]);
}


/******************************************************************************
 * Keypad_GetKey()
 * Scans the keypad and returns the pressed char.
 * Returns 0 if no key is pressed.
 ******************************************************************************/
char Keypad_GetKey(void)
{
    for (uint8_t col = 0; col < 4; col++)
    {
        // 1) Set ALL columns HIGH
        GPIOPinWrite(GPIO_PORTC_BASE,
                     col_pins[0] | col_pins[1] | col_pins[2] | col_pins[3],
                     col_pins[0] | col_pins[1] | col_pins[2] | col_pins[3]);

        // 2) Drive ONLY the current column LOW
        GPIOPinWrite(GPIO_PORTC_BASE, col_pins[col], 0);

        // settle
        SysCtlDelay(SysCtlClockGet() / 300000); // ~10�20 �s

        // 3) Read all rows
        uint32_t rows = GPIOPinRead(GPIO_PORTA_BASE,
                                    row_pins[0] | row_pins[1] | row_pins[2] | row_pins[3]);

        for (uint8_t row = 0; row < 4; row++)
        {
            if ((rows & row_pins[row]) == 0)  // Active LOW
            {
                // Wait for release
                while ((GPIOPinRead(GPIO_PORTA_BASE, row_pins[row]) & row_pins[row]) == 0) {};

                return keypad_codes[row][col];
            }
        }
    }

    return 0; // No key
}
