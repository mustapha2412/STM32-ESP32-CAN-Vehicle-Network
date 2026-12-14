/* ============================================================
 * main.c  —  stm32_ecu (Vehicle ECU of the CAN network)
 * C4.3a: PWM on PB7 (TIM4 CH2) follows the pedal. No motor yet.
 *   LED bar graph = pedal; hold the blue button = battery.
 *   Live Expressions: g_pedal_raw, g_batt_raw, g_pedal_pct
 * ============================================================ */

#include <stdint.h>
#include "ecu_config.h"    /* ADC_MAX              */
#include "board.h"         /* LEDs and blue button */
#include "adc.h"           /* ADC1 + DMA           */
#include "motor.h"         /* PWM on PB7           */

static volatile uint16_t g_pedal_raw   = 0U;   /* 0..4095               */
static volatile uint16_t g_batt_raw    = 0U;   /* 0..4095               */
static volatile uint8_t  g_pedal_pct   = 0U;   /* 0..100 %              */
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
    /* 1. LEDs + button, ADC1 + DMA, motor PWM (starts at 0 %) */
    board_init();
    adc1_init();
    motor_init();

    for (;;)
    {
        /* 2. Read the sensors (refreshed by the DMA) */
        g_pedal_raw = adc1_get_pedal();
        g_batt_raw  = adc1_get_battery();

        /* 3. Pedal 0..4095 -> 0..100 %, then to the PWM */
        g_pedal_pct = (uint8_t)(((uint32_t)g_pedal_raw * 100U) / ADC_MAX);
        motor_set_speed(g_pedal_pct);

        /* 4. LEDs */
        if (board_button_pressed() == 1U)
        {
            show_bar(g_batt_raw);
        }
        else
        {
            show_bar(g_pedal_raw);
        }

        if (adc1_overrun() == 1U)
        {
            g_adc_overrun = 1U;
        }
    }
}
