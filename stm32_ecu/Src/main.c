/* ============================================================
 * main.c  —  stm32_ecu (Vehicle ECU of the CAN network)
 * C4.2: pedal (PA1) + battery (PB0) read by ADC1 + DMA.
 *   LED bar graph = pedal; hold the blue button = battery.
 *   Live Expressions: g_pedal_raw, g_batt_raw, g_adc_overrun
 * ============================================================ */

#include <stdint.h>
#include "board.h"         /* LEDs and blue button */
#include "adc.h"           /* ADC1 + DMA           */

static volatile uint16_t g_pedal_raw   = 0U;   /* 0..4095               */
static volatile uint16_t g_batt_raw    = 0U;   /* 0..4095               */
static volatile uint8_t  g_adc_overrun = 0U;   /* 1 = a value was lost  */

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
    /* 1. LEDs + button, ADC1 + DMA (starts measuring in the background) */
    board_init();
    adc1_init();

    /* 2. The CPU only READS the latest values */
    for (;;)
    {
        g_pedal_raw = adc1_get_pedal();
        g_batt_raw  = adc1_get_battery();

        if (board_button_pressed() == 1U)
        {
            show_bar(g_batt_raw);       /* button held: battery */
        }
        else
        {
            show_bar(g_pedal_raw);      /* normal: pedal        */
        }

        if (adc1_overrun() == 1U)
        {
            g_adc_overrun = 1U;         /* should never happen  */
        }
    }
}
