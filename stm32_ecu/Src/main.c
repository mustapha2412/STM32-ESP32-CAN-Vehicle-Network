/* ============================================================
 * main.c  —  stm32_ecu (Vehicle ECU of the CAN network)
 * C4.3b: the motor follows the pedal through the TB6612FNG.
 *   Pedal = forward speed · hold the blue button = BRAKE.
 *   LED bar graph = pedal.
 *   Live Expressions: g_pedal_raw, g_batt_raw, g_pedal_pct, g_braking
 * ============================================================ */

#include <stdint.h>
#include "ecu_config.h"    /* ADC_MAX              */
#include "board.h"         /* LEDs and blue button */
#include "adc.h"           /* ADC1 + DMA           */
#include "motor.h"         /* TB6612FNG driver     */

static volatile uint16_t g_pedal_raw   = 0U;   /* 0..4095               */
static volatile uint16_t g_batt_raw    = 0U;   /* 0..4095               */
static volatile uint8_t  g_pedal_pct   = 0U;   /* 0..100 %              */
static volatile uint8_t  g_braking     = 0U;   /* 1 = button held       */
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
    /* 1. LEDs + button, ADC1 + DMA, motor (driver wakes up at speed 0) */
    board_init();
    adc1_init();
    motor_init();

    for (;;)
    {
        /* 2. Sensors */
        g_pedal_raw = adc1_get_pedal();
        g_batt_raw  = adc1_get_battery();
        g_pedal_pct = (uint8_t)(((uint32_t)g_pedal_raw * 100U) / ADC_MAX);

        /* 3. Brake has priority over the pedal */
        if (board_button_pressed() == 1U)
        {
            g_braking = 1U;
            motor_stop();
        }
        else
        {
            g_braking = 0U;
            motor_set_speed((int8_t)g_pedal_pct);
        }

        /* 4. LEDs */
        show_bar(g_pedal_raw);

        if (adc1_overrun() == 1U)
        {
            g_adc_overrun = 1U;
        }
    }
}
