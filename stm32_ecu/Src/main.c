/* ============================================================
 * main.c  —  stm32_ecu (Vehicle ECU of the CAN network)
 * C1.4a: setup mode -> bit timing -> filter -> start.
 * Green = all OK, red = a step failed.
 * ============================================================ */

#include <stdint.h>
#include "board.h"         /* LEDs and blue button */
#include "can.h"           /* CAN1 driver          */

int main(void)
{
    uint8_t ok = 0U;

    /* 1. LEDs + button */
    board_init();

    /* 2. CAN1: each step runs only if the previous one worked */
    if (can1_enter_init() == 1U)              /* close for setup  */
    {
        if (can1_set_bit_timing() == 1U)      /* speed + mode     */
        {
            if (can1_filter_accept_all() == 1U)   /* filter       */
            {
                ok = can1_start();            /* open             */
            }
        }
    }

    /* 3. Show the result */
    if (ok == 1U)
    {
        board_led_on(LED_GREEN);    /* CAN1 running in silent loopback */
    }
    else
    {
        board_led_on(LED_RED);      /* a step failed                   */
    }

    for (;;)
    {
    }
}
