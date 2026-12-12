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

/* Write the bit timing (500 kbit/s) and the mode into CAN_BTR.
 * Must be called in init mode.
 * Returns 1 if BTR reads back the expected value, 0 otherwise. */
uint8_t can1_set_bit_timing(void);

/* Filter bank 0: accept every message, store it in FIFO 0.
 * Returns 1 if the filter settings read back correctly, 0 otherwise. */
uint8_t can1_filter_accept_all(void);

/* Leave init mode: the controller starts sending/receiving.
 * Returns 1 = OK (INAK = 0), 0 = timeout. */
uint8_t can1_start(void);

#endif /* CAN_H */
