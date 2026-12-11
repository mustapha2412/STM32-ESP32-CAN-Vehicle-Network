/* ============================================================
 * main.c  —  stm32_ecu (Vehicle ECU of the CAN network)
 * C1.2: CAN1 setup mode + bit timing 500 kbit/s.
 * Green = both OK, red = a step failed.
 * ============================================================ */

#include <stdint.h>
#include "board.h"         /* LEDs and blue button */
#include "can.h"           /* CAN1 driver          */

int main(void)
{
    uint8_t ok = 0U;

    /* 1. LEDs + button */
    board_init();

    /* 2. CAN1 -> setup mode, then bit timing */
    if (can1_enter_init() == 1U)
    {
        ok = can1_set_bit_timing();
    }

    /* 3. Show the result */
    if (ok == 1U)
    {
        board_led_on(LED_GREEN);    /* setup mode + BTR accepted */
    }
    else
    {
        board_led_on(LED_RED);      /* something failed          */
    }

    for (;;)
    {
    }
}
