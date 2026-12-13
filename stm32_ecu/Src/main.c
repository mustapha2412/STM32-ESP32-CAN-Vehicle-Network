/* ============================================================
 * main.c  —  stm32_ecu (Vehicle ECU of the CAN network)
 * C4.1: read the pedal potentiometer (PA1) with ADC1.
 *   The 4 LEDs show the value as a bar graph.
 *   Live Expressions: g_pedal_raw (0..4095), g_adc_errors
 * ============================================================ */

#include <stdint.h>
#include "board.h"         /* LEDs and blue button */
#include "adc.h"           /* ADC1 driver          */

static volatile uint16_t g_pedal_raw  = 0U;   /* last pedal value (0..4095) */
static volatile uint32_t g_adc_errors = 0U;   /* conversions that timed out */

/* Bar graph: one LED per quarter of the range. */
static void show_bar(uint16_t v)
{
    if (v >= 819U)  { board_led_on(LED_GREEN);  } else { board_led_off(LED_GREEN);  }
    if (v >= 1638U) { board_led_on(LED_ORANGE); } else { board_led_off(LED_ORANGE); }
    if (v >= 2457U) { board_led_on(LED_RED);    } else { board_led_off(LED_RED);    }
    if (v >= 3276U) { board_led_on(LED_BLUE);   } else { board_led_off(LED_BLUE);   }
}

int main(void)
{
    uint16_t raw = 0U;

    /* 1. LEDs + button, ADC1 */
    board_init();
    adc1_init();

    /* 2. Read the pedal again and again */
    for (;;)
    {
        if (adc1_read(&raw) == 1U)
        {
            g_pedal_raw = raw;
            show_bar(raw);
        }
        else
        {
            g_adc_errors++;
        }
    }
}
