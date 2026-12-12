/* ============================================================
 * main.c  —  stm32_ecu (Vehicle ECU of the CAN network)
 * C1.4b: setup + send one message (mailbox 0).
 *   orange = setup chain OK (init -> timing -> filter -> start)
 *   green  = message sent OK
 *   red    = the send failed
 *   blue   = the setup chain failed
 * ============================================================ */

#include <stdint.h>
#include "board.h"         /* LEDs and blue button */
#include "can.h"           /* CAN1 driver          */

int main(void)
{
    uint8_t setup_ok = 0U;

    /* Test message: ID 0x100, 8 easy-to-recognise bytes */
    can_msg_t tx = { 0x100U, 8U, {0xDEU, 0xADU, 0xBEU, 0xEFU, 0x01U, 0x02U, 0x03U, 0x04U} };

    /* 1. LEDs + button */
    board_init();

    /* 2. CAN1 setup chain */
    if (can1_enter_init() == 1U)
    {
        if (can1_set_bit_timing() == 1U)
        {
            if (can1_filter_accept_all() == 1U)
            {
                setup_ok = can1_start();
            }
        }
    }

    /* 3. Show the setup result, then try to send */
    if (setup_ok == 1U)
    {
        board_led_on(LED_ORANGE);           /* setup OK */

        if (can1_send(&tx) == 1U)
        {
            board_led_on(LED_GREEN);        /* sent OK          */
        }
        else
        {
            board_led_on(LED_RED);          /* send failed      */
        }
    }
    else
    {
        board_led_on(LED_BLUE);             /* setup failed     */
    }

    for (;;)
    {
    }
}
