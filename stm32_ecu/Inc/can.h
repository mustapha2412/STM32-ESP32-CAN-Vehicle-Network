/* ============================================================
 * can.h
 * CAN1 (bxCAN) driver for the STM32F407.
 * ============================================================ */

#ifndef CAN_H
#define CAN_H

#include <stdint.h>

/* One CAN message: ID + length + up to 8 data bytes */
typedef struct
{
    uint16_t id;        /* 11-bit ID (0x000 - 0x7FF)    */
    uint8_t  len;       /* number of data bytes (0 - 8) */
    uint8_t  data[8];   /* the data bytes               */
} can_msg_t;

/* Power CAN1, connect its pins, wake it up, enter init (setup) mode.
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

/* Send one message with TX mailbox 0 and wait until it is sent.
 * Returns 1 = sent OK, 0 = bad message, mailbox busy, timeout or error. */
uint8_t can1_send(const can_msg_t *msg);

/* Read the oldest message from FIFO 0 (does not wait).
 * Returns 1 = a message was copied into *msg, 0 = FIFO 0 is empty. */
uint8_t can1_receive(can_msg_t *msg);

#endif /* CAN_H */
