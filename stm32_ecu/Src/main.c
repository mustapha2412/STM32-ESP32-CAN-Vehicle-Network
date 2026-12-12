/* ============================================================
 * main.c  —  stm32_ecu (Vehicle ECU of the CAN network)
 * C1.4: loopback test with CAN_TEST_FRAMES (1000) messages.
 *   orange = setup OK
 *   green  = all messages came back identical
 *   red    = setup failed, or at least one error
 *   Live Expressions: g_sent, g_ok, g_errors
 * ============================================================ */

#include <stdint.h>
#include "ecu_config.h"    /* CAN_RX_TIMEOUT, CAN_TEST_FRAMES */
#include "board.h"         /* LEDs and blue button             */
#include "can.h"           /* CAN1 driver                      */

/* Test counters: volatile -> the debugger always sees the real value */
static volatile uint32_t g_sent   = 0U;   /* messages sent OK            */
static volatile uint32_t g_ok     = 0U;   /* received back identical     */
static volatile uint32_t g_errors = 0U;   /* send, receive or compare failed */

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

/* Send one message, wait for it in FIFO 0, compare.
 * Returns 1 = came back identical, 0 = any failure. */
static uint8_t loopback_one(const can_msg_t *tx)
{
    uint8_t   result = 0U;
    uint8_t   got    = 0U;
    uint32_t  tries  = 0U;
    can_msg_t rx;

    if (can1_send(tx) == 1U)
    {
        g_sent++;

        /* wait (with a limit) until the message is in FIFO 0 */
        while ((got == 0U) && (tries < CAN_RX_TIMEOUT))
        {
            got = can1_receive(&rx);
            tries++;
        }

        if ((got == 1U) && (msg_equal(tx, &rx) == 1U))
        {
            result = 1U;
        }
    }

    return result;
}

int main(void)
{
    uint8_t   setup_ok = 0U;
    uint32_t  i;
    uint8_t   k;
    can_msg_t tx;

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
        board_led_on(LED_RED);              /* setup failed */
    }
    else
    {
        board_led_on(LED_ORANGE);           /* setup OK     */

        /* 3. The test: a different message every time */
        for (i = 0U; i < CAN_TEST_FRAMES; i++)
        {
            tx.id  = (uint16_t)(i & 0x7FFU);        /* ID = i           */
            tx.len = (uint8_t)(i % 9U);             /* length 0..8      */
            for (k = 0U; k < 8U; k++)
            {
                tx.data[k] = (uint8_t)(i + k);      /* changing bytes   */
            }

            if (loopback_one(&tx) == 1U)
            {
                g_ok++;
            }
            else
            {
                g_errors++;
            }
        }

        /* 4. Result */
        if ((g_ok == CAN_TEST_FRAMES) && (g_errors == 0U))
        {
            board_led_on(LED_GREEN);        /* 1000 / 1000 */
        }
        else
        {
            board_led_on(LED_RED);          /* at least one error */
        }
    }

    for (;;)
    {
    }
}
