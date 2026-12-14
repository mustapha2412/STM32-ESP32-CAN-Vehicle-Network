/* ============================================================
 * motor.c
 * Motor PWM: TIM4 channel 2 on PB7 (AF2, DS8626).
 * Registers: RM0090 chapter 18 (TIM2 to TIM5).
 * ============================================================ */

#include "stm32f407xx.h"   /* registers: RCC, GPIOB, TIM4 */
#include "ecu_config.h"    /* MOTOR_PWM_* settings         */
#include "motor.h"

/* ---------- private ---------- */

/* PB7 -> alternate function 2 (TIM4_CH2) */
static void motor_pins_init(void)
{
    RCC->AHB1ENR |= (1U << 1);              /* GPIOB clock (bit 1)        */

    GPIOB->MODER &= ~(3U << 14);            /* PB7: bits 15:14 ...        */
    GPIOB->MODER |=  (2U << 14);            /* ... = 10 alternate function */

    GPIOB->AFR[0] &= ~(0xFU << 28);         /* PB7: AFRL bits 31:28 ...   */
    GPIOB->AFR[0] |=  (2U << 28);           /* ... = 2 (TIM4)              */
}

/* ---------- public ---------- */

void motor_init(void)
{
    /* 1. TIM4 clock on (RCC_APB1ENR bit 2) */
    RCC->APB1ENR |= (1U << 2);

    /* 2. Pin PB7 -> TIM4_CH2 */
    motor_pins_init();

    /* 3. Frequency: 16 MHz / (PSC + 1) / (ARR + 1) = 20 kHz */
    TIM4->PSC = MOTOR_PWM_PSC;
    TIM4->ARR = MOTOR_PWM_ARR;

    /* 4. Channel 2 output off while we configure it (CC2E = 0, bit 4):
     *    CC2S can only be written when the channel is off */
    TIM4->CCER &= ~(1U << 4);

    /* 5. Channel 2 = OUTPUT (CC2S = 00, bits 9:8),
     *    PWM mode 1 (OC2M = 110, bits 14:12), preload (OC2PE = 1, bit 11) */
    TIM4->CCMR1 &= ~((3U << 8) | (7U << 12));
    TIM4->CCMR1 |=  (6U << 12) | (1U << 11);

    /* 6. Start at 0 % */
    TIM4->CCR2 = 0U;

    /* 7. Channel 2 output on (CC2E = 1, bit 4), active high (CC2P = 0, bit 5) */
    TIM4->CCER &= ~(1U << 5);
    TIM4->CCER |=  (1U << 4);

    /* 8. ARR preload (ARPE, bit 7), load PSC/ARR now (EGR UG), counter on (CEN) */
    TIM4->CR1 |= (1U << 7);
    TIM4->EGR  = (1U << 0);
    TIM4->CR1 |= (1U << 0);
}

void motor_set_speed(uint8_t percent)
{
    uint32_t p = percent;

    if (p > 100U)
    {
        p = 100U;                           /* never more than 100 % */
    }

    /* % -> counts: 100 % = 800 counts */
    TIM4->CCR2 = (p * MOTOR_PWM_STEPS) / 100U;
}
