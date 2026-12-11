/* ============================================================
 * main.c  —  stm32_ecu (Vehicle ECU of the CAN network)
 * C1.1: CAN1 enters setup mode. Green = OK, red = no answer.
 * ============================================================ */

#include <stdint.h>
#include "board.h"         /* LEDs and blue button */
#include "can.h"           /* CAN1 driver          */

int main(void)
{
    /* 1. LEDs + button */
    board_init();

    /* 2. CAN1 -> setup mode, show the result on the LEDs */
    if (can1_enter_init() == 1U)
    {
        board_led_on(LED_GREEN);    /* CAN1 answered: in setup mode */
    }
    else
    {
        board_led_on(LED_RED);      /* CAN1 never answered          */
    }

    for (;;)
    {
    }
}
