/* ============================================================
 * adc.c
 * ADC1 driver. Registers: RM0090 chapter 13 (ADC).
 * Pin: PA1 = ADC123_IN1 (DS8626 pin definitions).
 * ============================================================ */

#include "stm32f407xx.h"   /* registers: RCC, GPIOA, ADC1, ADC123_COMMON */
#include "ecu_config.h"    /* ADC settings                                */
#include "adc.h"

/* ---------- private ---------- */

/* PA1 in analog mode (MODER = 11), no pull-up / pull-down. */
static void adc1_pins_init(void)
{
    RCC->AHB1ENR |= (1U << 0);          /* GPIOA clock on (bit 0)         */
    GPIOA->MODER |= (3U << 2);          /* PA1: MODER bits 3:2 = 11       */
    GPIOA->PUPDR &= ~(3U << 2);         /* PA1: no pull (bits 3:2 = 00)   */
}

/* ---------- public ---------- */

void adc1_init(void)
{
    volatile uint32_t wait;

    /* 1. ADC1 clock on (RCC_APB2ENR bit 8) */
    RCC->APB2ENR |= (1U << 8);

    /* 2. Pin PA1 -> analog */
    adc1_pins_init();

    /* 3. ADC clock = PCLK2 / 2 = 8 MHz (ADC_CCR ADCPRE bits 17:16 = 00) */
    ADC123_COMMON->CCR &= ~(3U << 16);

    /* 4. 12-bit (CR1 RES = 00), right aligned (CR2 ALIGN = 0),
     *    one conversion per start (CR2 CONT = 0)                 */
    ADC1->CR1 &= ~(3U << 24);
    ADC1->CR2 &= ~(1U << 11);
    ADC1->CR2 &= ~(1U << 1);

    /* 5. Sampling time of the pedal channel: 84 cycles.
     *    SMPR2 has 3 bits per channel: channel n -> bits (3n+2):(3n) */
    ADC1->SMPR2 &= ~(7U << (3U * ADC_PEDAL_CHANNEL));
    ADC1->SMPR2 |=  (ADC_SAMPLE_84CYC << (3U * ADC_PEDAL_CHANNEL));

    /* 6. Sequence: 1 conversion (SQR1 L = 0), 1st = pedal channel (SQR3 SQ1) */
    ADC1->SQR1 &= ~(0xFU << 20);
    ADC1->SQR3  = ADC_PEDAL_CHANNEL;

    /* 7. Power on (CR2 ADON = 1), then wait tSTAB before converting */
    ADC1->CR2 |= (1U << 0);
    for (wait = 0U; wait < ADC_STAB_LOOPS; wait++)
    {
    }
}

uint8_t adc1_read(uint16_t *value)
{
    uint32_t timeout = ADC_TIMEOUT;
    uint8_t  result  = 1U;

    /* 1. Start: CR2 SWSTART = 1 (bit 30) */
    ADC1->CR2 |= (1U << 30);

    /* 2. Wait: SR EOC = 1 (bit 1) -> conversion done */
    while (((ADC1->SR & (1U << 1)) == 0U) && (result == 1U))
    {
        timeout--;
        if (timeout == 0U)
        {
            result = 0U;            /* never finished */
        }
    }

    /* 3. Read: DR bits 11:0 (reading DR also clears EOC) */
    if (result == 1U)
    {
        *value = (uint16_t)(ADC1->DR & 0xFFFU);
    }

    return result;
}
