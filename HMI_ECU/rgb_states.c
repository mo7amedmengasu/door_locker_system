#include "rgb_states.h"

#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"

/* Onboard RGB LED pins */
#define LED_PORT        GPIO_PORTF_BASE
#define RED_PIN         GPIO_PIN_1
#define BLUE_PIN        GPIO_PIN_2
#define GREEN_PIN       GPIO_PIN_3

/* Simple blocking delay based on SysCtlDelay */
static void DelayMs(uint32_t ms)
{
    SysCtlDelay((SysCtlClockGet() / 3000) * ms);
}

/* LED helpers ------------------------------------- */

static void RGB_allOff(void)
{
    GPIOPinWrite(LED_PORT, RED_PIN | GREEN_PIN | BLUE_PIN, 0);
}

static void RGB_redOn(void)
{
    GPIOPinWrite(LED_PORT, RED_PIN, RED_PIN);
}

static void RGB_greenOn(void)
{
    GPIOPinWrite(LED_PORT, GREEN_PIN, GREEN_PIN);
}

static void RGB_blueOn(void)
{
    GPIOPinWrite(LED_PORT, BLUE_PIN, BLUE_PIN);
}

/* Blink helper */
static void blink(uint8_t pin, int times, int period_ms)
{
    for (int i = 0; i < times; i++)
    {
        GPIOPinWrite(LED_PORT, pin, pin);
        DelayMs(period_ms);

        GPIOPinWrite(LED_PORT, pin, 0);
        DelayMs(period_ms);
    }
}

/* Initialization ---------------------------------- */
void RGB_Init(void)
{
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF));

    /* Unlock PF0 if needed (not used here, but safe) */
    // HWREG(GPIO_PORTF_BASE + GPIO_O_LOCK) = GPIO_LOCK_KEY;
    // HWREG(GPIO_PORTF_BASE + GPIO_O_CR) |= 0x01;

    GPIOPinTypeGPIOOutput(LED_PORT, RED_PIN | GREEN_PIN | BLUE_PIN);
    RGB_allOff();
}

/* Main LED state controller ------------------------ */
void LED_setState(LED_State state)
{
    RGB_allOff();

    switch(state)
    {
        case LED_IDLE_BLUE:
            RGB_blueOn();
            break;

        case LED_ENTER_PASSWORD:
            RGB_blueOn();
            RGB_greenOn();   // Cyan
            break;

        case LED_PROCESSING:
            RGB_redOn();
            RGB_greenOn();   // Yellow
            break;

        case LED_SUCCESS_GREEN:
            RGB_greenOn();
            break;

        case LED_ERROR_RED:
            RGB_redOn();
            break;

        case LED_LOCKOUT_RED:
            RGB_redOn();
            break;

        case LED_ADJUST_TIMEOUT:
            RGB_redOn();
            RGB_blueOn();    // Purple
            break;

        case LED_DOOR_OPENING:
            RGB_greenOn();
            break;

        case LED_WRONG_PASSWORD_BLINK:
            blink(RED_PIN, 2, 150);
            break;

        case LED_DOOR_ABOUT_TO_CLOSE_BLINK:
            blink(GREEN_PIN, 2, 180);
            break;

        case LED_OFF:
        default:
            RGB_allOff();
            break;
    }
}
