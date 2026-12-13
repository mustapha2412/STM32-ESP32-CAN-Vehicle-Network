/* ============================================================
 * ecu_config.h
 * All settings of the stm32_ecu project in one place.
 * ============================================================ */

#ifndef ECU_CONFIG_H
#define ECU_CONFIG_H

/* ---- CAN ---- */
#define CAN_INIT_TIMEOUT   100000UL   /* loop count before giving up (a few ms) */
#define CAN_TX_TIMEOUT     100000UL   /* loop count to wait for "sent"          */
#define CAN_RX_TIMEOUT     100000UL   /* loop count to wait for a message       */

/* Bit timing for 500 kbit/s with APB1 = 16 MHz (HSI).
 * Real values here; can.c writes (value - 1) into CAN_BTR.
 * 16 MHz / 2 = 8 MHz -> 1 tq = 125 ns
 * 1 bit = SYNC 1 + BS1 13 + BS2 2 = 16 tq = 2 us -> 500 kbit/s
 * Sample point = (1 + 13) / 16 = 87.5 %                      */
#define CAN_PRESCALER      2U
#define CAN_BS1_TQ         13U
#define CAN_BS2_TQ         2U
#define CAN_SJW_TQ         1U

/* 1 = silent loopback (talks to itself, no transceiver needed) */
#define CAN_SILENT_LOOPBACK  1U

/* ---- ADC ---- */
#define ADC_PEDAL_CHANNEL  1U         /* PA1 = ADC1 channel 1 (must be 0..9 for SMPR2) */
#define ADC_SAMPLE_84CYC   4U         /* SMPx code 100 = 84 cycles = 10.5 us at 8 MHz  */
#define ADC_STAB_LOOPS     1000UL     /* wait after ADON (tSTAB = 3 us, DS8626)        */
#define ADC_TIMEOUT        10000UL    /* loop count to wait for end of conversion      */

/* ---- Tests ---- */
#define CAN_TEST_FRAMES    1000UL     /* messages in the loopback test */

#endif /* ECU_CONFIG_H */
