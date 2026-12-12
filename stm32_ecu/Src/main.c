/* ============================================================
 * main.c  —  stm32_ecu (Vehicle ECU of the CAN network)
 * C1.4c: send one message, read it back from FIFO 0, compare.
 *   orange = setup OK
 *   green  = message sent OK
 *   blue   = received, identical, and FIFO 0 empty afterwards
 *   red    = something failed
 *   Success = orange + green + blue
 * ============================================================ */

#include <stdint.h>
#include "ecu_config.h"    /* CAN_RX_TIMEOUT       */
#include "board.h"         /* LEDs and blue button */
#include "can.h"           /* CAN1 driver          */

/* Returns 1 if both messages have the same ID, length and data bytes. */
static uint8_t msg_equal(const can_msg_t *a, const can_msg_t *b)
{
    uint8_t same = 1U;
    uint8_t i;

    if ((a->id != b->id) || (a->len != b->len))
    {
        same = 0U;
    }
    else
    {
        for (i = 0U; i < a->len; i++)
        {
            if (a->data[i] != b->data[i])
            {
                same = 0U;
            }
        }
    }

    return same;
}

int main(void)
{
    uint8_t   setup_ok = 0U;
    uint8_t   got      = 0U;
    uint32_t  tries    = 0U;
    can_msg_t rx;
    can_msg_t extra;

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

    if (setup_ok == 0U)
    {
        board_led_on(LED_RED);                      /* setup failed */
    }
    else
    {
        board_led_on(LED_ORANGE);                   /* setup OK     */

        /* 3. Send */
        if (can1_send(&tx) == 0U)
        {
            board_led_on(LED_RED);                  /* send failed  */
        }
        else
        {
            board_led_on(LED_GREEN);                /* sent OK      */

            /* 4. Wait (with a limit) until the message is in FIFO 0 */
            while ((got == 0U) && (tries < CAN_RX_TIMEOUT))
            {
                got = can1_receive(&rx);
                tries++;
            }

            /* 5. Received + identical + FIFO now empty? */
            if ((got == 1U) &&
                (msg_equal(&tx, &rx) == 1U) &&
                (can1_receive(&extra) == 0U))
            {
                board_led_on(LED_BLUE);             /* loop closed! */
            }
            else
            {
                board_led_on(LED_RED);              /* receive problem */
            }
        }
    }

    for (;;)
    {
    }
}
