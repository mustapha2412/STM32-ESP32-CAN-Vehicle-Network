/* ============================================================
 * adc.h
 * ADC1 driver: reads the pedal potentiometer (PA1, channel 1).
 * ============================================================ */

#ifndef ADC_H
#define ADC_H

#include <stdint.h>

/* Clock, pin PA1 in analog mode, 12-bit, single conversion, power on. */
void adc1_init(void);

/* Start one conversion and wait for the result (0..4095).
 * Returns 1 = OK (*value written), 0 = timeout. */
uint8_t adc1_read(uint16_t *value);

#endif /* ADC_H */
