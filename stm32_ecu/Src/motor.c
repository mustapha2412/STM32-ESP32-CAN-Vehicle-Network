/* ============================================================
 * motor.c
 * Motor through a TB6612FNG (Toshiba datasheet, H-SW control table).
 * PWM: TIM4 channel 2 on PB7 (AF2, DS8626) - RM0090 chapter 18.
 * Control pins: PE7 = AIN1, PE8 = AIN2, PE10 = STBY - RM0090 chapter 8.
 * ============================================================ */

#include "stm32f407xx.h"   /* registers: RCC, GPIOB, GPIOE, TIM4 */
#include "ecu_config.h"    /* MOTOR_* settings                    */
#include "motor.h"

/* ---------- private ---------- */

/* Set (1) or clear (0) one GPIOE pin with BSRR (one write, no read-modify-write) */
static void motor_pin_write(uint32_t pin, uint8_t level)
{
    if (level == 1U)
    {
        GPIOE->BSRR = (1U << pin);              /* bits 0-15: set to 1   */
    }
    else
    {
        GPIOE->BSRR = (1U << (pin + 16U));      /* bits 16-31: set to 0  */
    }
}

/* PB7 -> TIM4_CH2 (AF2). PE7, PE8, PE10 -> outputs, all LOW first. */
static void motor_pins_init(void)
{
    /* 1. GPIOB (bit 1) and GPIOE (bit 4) clocks */
    RCC->AHB1ENR |= (1U << 1) | (1U << 4);

    /* 2. PB7: alternate function (MODER 15:14 = 10), AF2 = TIM4 (AFRL 31:28) */
    GPIOB->MODER  &= ~(3U << 14);
    GPIOB->MODER  |=  (2U << 14);
    GPIOB->AFR[0] &= ~(0xFU << 28);
    GPIOB->AFR[0] |=  (2U << 28);

    /* 3. Control pins LOW *before* they become outputs:
     *    STBY = 0 -> driver off, the motor cannot move during setup */
    motor_pin_write(MOTOR_STBY_PIN, 0U);
    motor_pin_write(MOTOR_AIN1_PIN, 0U);
    motor_pin_write(MOTOR_AIN2_PIN, 0U);

    /* 4. PE7, PE8, PE10 as outputs: MODERx = 01 (2 bits per pin: 2*pin) */
    GPIOE->MODER &= ~((3U << (2U * MOTOR_AIN1_PIN)) |
                      (3U << (2U * MOTOR_AIN2_PIN)) |
                      (3U << (2U * MOTOR_STBY_PIN)));
    GPIOE->MODER |=   (1U << (2U * MOTOR_AIN1_PIN)) |
                      (1U << (2U * MOTOR_AIN2_PIN)) |
                      (1U << (2U * MOTOR_STBY_PIN));
}

/* ---------- public ---------- */

void motor_init(void)
{
    /* 1. TIM4 clock on (RCC_APB1ENR bit 2) */
    RCC->APB1ENR |= (1U << 2);

    /* 2. Pins (driver in standby, AIN1 = AIN2 = 0) */
    motor_pins_init();

    /* 3. Frequency: 16 MHz / (PSC + 1) / (ARR + 1) = 20 kHz */
    TIM4->PSC = MOTOR_PWM_PSC;
    TIM4->ARR = MOTOR_PWM_ARR;

    /* 4. Channel 2 off while we configure it (CC2E = 0): CC2S is writable only then */
    TIM4->CCER &= ~(1U << 4);

    /* 5. Channel 2 = output (CC2S = 00), PWM mode 1 (OC2M = 110), preload (OC2PE = 1) */
    TIM4->CCMR1 &= ~((3U << 8) | (7U << 12));
    TIM4->CCMR1 |=  (6U << 12) | (1U << 11);

    /* 6. Start at 0 % */
    TIM4->CCR2 = 0U;

    /* 7. Channel 2 output on (CC2E = 1), active high (CC2P = 0) */
    TIM4->CCER &= ~(1U << 5);
    TIM4->CCER |=  (1U << 4);

    /* 8. ARR preload, load PSC/ARR now (UG), counter on (CEN) */
    TIM4->CR1 |= (1U << 7);
    TIM4->EGR  = (1U << 0);
    TIM4->CR1 |= (1U << 0);

    /* 9. Everything ready: wake the driver up (STBY = 1). Speed is 0 -> coast. */
    motor_pin_write(MOTOR_STBY_PIN, 1U);
}

void motor_set_speed(int8_t speed)
{
    int32_t  s   = speed;
    uint32_t mag = 0U;

    /* 1. Limit to -100..100 */
    if (s > 100)
    {
        s = 100;
    }
    if (s < -100)
    {
        s = -100;
    }

    /* 2. Direction (TB6612 table) and magnitude */
    if (s > 0)
    {
        motor_pin_write(MOTOR_AIN1_PIN, 1U);    /* forward: 1 / 0 */
        motor_pin_write(MOTOR_AIN2_PIN, 0U);
        mag = (uint32_t)s;
    }
    else if (s < 0)
    {
        motor_pin_write(MOTOR_AIN1_PIN, 0U);    /* backward: 0 / 1 */
        motor_pin_write(MOTOR_AIN2_PIN, 1U);
        mag = (uint32_t)(-s);
    }
    else
    {
        motor_pin_write(MOTOR_AIN1_PIN, 0U);    /* coast: 0 / 0 */
        motor_pin_write(MOTOR_AIN2_PIN, 0U);
        mag = 0U;
    }

    /* 3. % -> PWM counts: 100 % = 800 */
    TIM4->CCR2 = (mag * MOTOR_PWM_STEPS) / 100U;
}

void motor_stop(void)
{
    /* Brake: PWM 0 and AIN1 = AIN2 = 1 (TB6612 "short brake") */
    TIM4->CCR2 = 0U;
    motor_pin_write(MOTOR_AIN1_PIN, 1U);
    motor_pin_write(MOTOR_AIN2_PIN, 1U);
}
