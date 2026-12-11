/* ============================================================
 * board.c
 * STM32F407G-DISC1 board: 4 LEDs on port D, blue button on PA0.
 * Registers: RM0090 chapter 7 (RCC) and chapter 8 (GPIO).
 * ============================================================ */

#include "stm32f407xx.h"   /* registers: RCC, GPIOA, GPIOD */
#include "board.h"

void board_init(void)
{
    /* 1. Clocks: GPIOA (bit 0) for the button, GPIOD (bit 3) for the LEDs
     *    RCC_AHB1ENR, RM0090 §7.3.10 */
    RCC->AHB1ENR |= (1U << 0) | (1U << 3);

    /* 2. PA0 (blue button) as input: MODER0 = 00 (bits 1:0) */
    GPIOA->MODER &= ~(3U << 0);

    /* 3. PD12..PD15 as outputs: MODERx = 01
     *    PD12 -> bits 25:24, PD13 -> 27:26, PD14 -> 29:28, PD15 -> 31:30 */
    GPIOD->MODER &= ~((3U << 24) | (3U << 26) | (3U << 28) | (3U << 30));
    GPIOD->MODER |=   (1U << 24) | (1U << 26) | (1U << 28) | (1U << 30);

    /* 4. Start with all 4 LEDs off */
    GPIOD->BSRR = (1U << (LED_GREEN + 16U)) | (1U << (LED_ORANGE + 16U)) |
                  (1U << (LED_RED   + 16U)) | (1U << (LED_BLUE   + 16U));
}

uint8_t board_button_pressed(void)
{
    /* Discovery board: pressed = 1, released = 0 (IDR bit 0) */
    return ((GPIOA->IDR & (1U << 0)) != 0U) ? 1U : 0U;
}

/* BSRR (RM0090 §8.4.7): bits 0-15 set a pin to 1, bits 16-31 reset it to 0.
 * One write, no read-modify-write -> safe even with interrupts later. */
void board_led_on(uint8_t led)
{
    GPIOD->BSRR = (1U << led);
}

void board_led_off(uint8_t led)
{
    GPIOD->BSRR = (1U << (led + 16U));
}
