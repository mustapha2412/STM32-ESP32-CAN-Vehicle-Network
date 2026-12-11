/* ============================================================
 * board.h
 * STM32F407G-DISC1 board: 4 LEDs on port D, blue button on PA0.
 * (see UM1472, "LEDs" and "Push buttons")
 * ============================================================ */

#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

/* LED pin numbers on port D */
#define LED_GREEN    12U   /* PD12 */
#define LED_ORANGE   13U   /* PD13 */
#define LED_RED      14U   /* PD14 */
#define LED_BLUE     15U   /* PD15 */

/* Turn on the GPIO clocks, configure the button and the 4 LED pins. */
void board_init(void);

/* Returns 1 if the blue button is pressed, 0 otherwise. */
uint8_t board_button_pressed(void);

/* Turn one LED on / off. 'led' = LED_GREEN, LED_ORANGE, LED_RED or LED_BLUE. */
void board_led_on(uint8_t led);
void board_led_off(uint8_t led);

#endif /* BOARD_H */
