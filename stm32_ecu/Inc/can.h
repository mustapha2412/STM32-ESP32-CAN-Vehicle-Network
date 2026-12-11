/* ============================================================
 * can.h
 * CAN1 (bxCAN) driver for the STM32F407.
 * ============================================================ */

#ifndef CAN_H
#define CAN_H

#include <stdint.h>

/* Power CAN1, wake it up and put it in initialization (setup) mode.
 * Returns 1 = OK, 0 = no answer (timeout). */
uint8_t can1_enter_init(void);

#endif /* CAN_H */
