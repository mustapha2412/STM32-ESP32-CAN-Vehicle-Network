/* ============================================================
 * motor.h
 * Traction motor (simulated EV): PWM on TIM4 CH2 (PB7).
 * Direction pins and the driver come in C4.3b.
 * ============================================================ */

#ifndef MOTOR_H
#define MOTOR_H

#include <stdint.h>

/* PB7 + TIM4 CH2: 20 kHz PWM, starts at 0 %. */
void motor_init(void);

/* Speed in % (0..100). Values above 100 are limited to 100. */
void motor_set_speed(uint8_t percent);

#endif /* MOTOR_H */
