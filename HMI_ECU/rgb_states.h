#ifndef RGB_STATES_H
#define RGB_STATES_H

#include <stdint.h>
#include <stdbool.h>

/* RGB state machine states */
typedef enum
{
    LED_OFF = 0,
    LED_IDLE_BLUE,
    LED_ENTER_PASSWORD,
    LED_PROCESSING,
    LED_SUCCESS_GREEN,
    LED_ERROR_RED,
    LED_LOCKOUT_RED,
    LED_ADJUST_TIMEOUT,
    LED_DOOR_OPENING,
    LED_WRONG_PASSWORD_BLINK,
    LED_DOOR_ABOUT_TO_CLOSE_BLINK
} LED_State;

/* Public API */
void RGB_Init(void);
void LED_setState(LED_State state);

#endif
