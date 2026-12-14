/* ============================================================
 * adc.h
 * ADC1 + DMA2: reads the pedal (PA1) and battery (PB0) pots
 * continuously in the background.
 * ============================================================ */

#ifndef ADC_H
#define ADC_H

#include <stdint.h>

/* Pins, DMA2 Stream 0, ADC1 scan + continuous, then start. */
void adc1_init(void);

/* Latest values (0..4095), refreshed by the DMA in the background. */
uint16_t adc1_get_pedal(void);
uint16_t adc1_get_battery(void);

/* Returns 1 if the ADC lost a value (overrun), 0 otherwise. */
uint8_t adc1_overrun(void);

#endif /* ADC_H */
