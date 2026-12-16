/* ============================================================
 * motor.h
 * Traction motor (simulated EV) through a TB6612FNG driver.
 * PWM: TIM4 CH2 (PB7) · AIN1 PE7 · AIN2 PE8 · STBY PE10
 * Only this module knows the driver: swap the driver -> change motor.c only.
 * ============================================================ */

#ifndef MOTOR_H
#define MOTOR_H

#include <stdint.h>

/* Pins + 20 kHz PWM. The driver stays in standby until the end,
 * then the motor starts at speed 0 (coast). */
void motor_init(void);

/* Speed in % : +1..+100 = forward, -1..-100 = backward, 0 = coast.
 * Values outside -100..100 are limited. */
void motor_set_speed(int8_t speed);

/* Brake: AIN1 = AIN2 = 1 (motor terminals shorted), PWM 0. */
void motor_stop(void);

#endif /* MOTOR_H */
