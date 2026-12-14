/* ============================================================
 * adc.c
 * ADC1 + DMA2 Stream 0 (channel 0).
 * Registers: RM0090 chapter 13 (ADC), chapter 10 (DMA).
 * Pins: PA1 = ADC123_IN1 (pedal), PB0 = ADC12_IN8 (battery).
 * ============================================================ */

#include "stm32f407xx.h"   /* registers: RCC, GPIO, ADC1, DMA2 */
#include "ecu_config.h"    /* ADC settings                     */
#include "adc.h"

/* ---------- private ---------- */

/* The DMA writes here: [0] = pedal (SQ1), [1] = battery (SQ2) */
static volatile uint16_t adc_buf[ADC_NB_CHANNELS];

/* PA1 and PB0 in analog mode (MODER = 11), no pull-up / pull-down. */
static void adc1_pins_init(void)
{
    RCC->AHB1ENR |= (1U << 0) | (1U << 1);  /* GPIOA (bit 0), GPIOB (bit 1) */

    GPIOA->MODER |=  (3U << 2);             /* PA1: bits 3:2 = 11 */
    GPIOA->PUPDR &= ~(3U << 2);

    GPIOB->MODER |=  (3U << 0);             /* PB0: bits 1:0 = 11 */
    GPIOB->PUPDR &= ~(3U << 0);
}

/* DMA2 Stream 0, channel 0: copy ADC1_DR into adc_buf[], circular. */
static void adc1_dma_init(void)
{
    /* 1. DMA2 clock on (RCC_AHB1ENR bit 22) */
    RCC->AHB1ENR |= (1U << 22);

    /* 2. Stream off (EN = 0) and wait until it is really off */
    DMA2_Stream0->CR &= ~(1U << 0);
    while ((DMA2_Stream0->CR & (1U << 0)) != 0U)
    {
    }

    /* 3. Clear old stream 0 flags (LIFCR bits 0, 2, 3, 4, 5) */
    DMA2->LIFCR = 0x3DU;

    /* 4. From, to, how many */
    DMA2_Stream0->PAR  = (uint32_t)&ADC1->DR;     /* from: ADC result      */
    DMA2_Stream0->M0AR = (uint32_t)adc_buf;       /* to:   our array       */
    DMA2_Stream0->NDTR = ADC_NB_CHANNELS;         /* 2 values per round    */

    /* 5. Settings. DIR = 00 (peripheral -> memory) and PINC = 0
     *    (always read the same DR) are the 0 bits we leave out. */
    DMA2_Stream0->CR = (0U << 25)     /* CHSEL = 0: channel 0 = ADC1      */
                     | (1U << 13)     /* MSIZE = 01: 16-bit into memory    */
                     | (1U << 11)     /* PSIZE = 01: 16-bit from ADC_DR    */
                     | (1U << 10)     /* MINC  = 1: next box each time     */
                     | (1U << 8);     /* CIRC  = 1: after the last, restart */

    /* 6. Stream on */
    DMA2_Stream0->CR |= (1U << 0);
}

/* ---------- public ---------- */

void adc1_init(void)
{
    volatile uint32_t wait;

    /* 1. ADC1 clock on (RCC_APB2ENR bit 8) */
    RCC->APB2ENR |= (1U << 8);

    /* 2. Pins and DMA (the delivery worker must be ready first) */
    adc1_pins_init();
    adc1_dma_init();

    /* 3. ADC clock = PCLK2 / 2 = 8 MHz (ADC_CCR ADCPRE = 00) */
    ADC123_COMMON->CCR &= ~(3U << 16);

    /* 4. CR1: 12-bit (RES = 00), SCAN = 1 (convert the whole list) */
    ADC1->CR1 &= ~(3U << 24);
    ADC1->CR1 |=  (1U << 8);

    /* 5. CR2: right aligned (ALIGN = 0), continuous (CONT = 1),
     *    DMA requests on (DMA = 1) and forever (DDS = 1)       */
    ADC1->CR2 &= ~(1U << 11);
    ADC1->CR2 |=  (1U << 1);
    ADC1->CR2 |=  (1U << 8) | (1U << 9);

    /* 6. Sampling time 84 cycles for both channels (SMPR2: 3 bits per channel) */
    ADC1->SMPR2 &= ~((7U << (3U * ADC_PEDAL_CHANNEL)) | (7U << (3U * ADC_BATT_CHANNEL)));
    ADC1->SMPR2 |=   (ADC_SAMPLE_84CYC << (3U * ADC_PEDAL_CHANNEL)) |
                     (ADC_SAMPLE_84CYC << (3U * ADC_BATT_CHANNEL));

    /* 7. Playlist: L = 2 - 1 = 1, SQ1 = pedal (bits 4:0), SQ2 = battery (bits 9:5) */
    ADC1->SQR1 = ((ADC_NB_CHANNELS - 1U) << 20);
    ADC1->SQR3 = (ADC_PEDAL_CHANNEL << 0) | (ADC_BATT_CHANNEL << 5);

    /* 8. Power on (ADON), wait tSTAB, then start ONCE:
     *    continuous mode keeps it running after that */
    ADC1->CR2 |= (1U << 0);
    for (wait = 0U; wait < ADC_STAB_LOOPS; wait++)
    {
    }
    ADC1->CR2 |= (1U << 30);    /* SWSTART */
}

uint16_t adc1_get_pedal(void)
{
    return adc_buf[0];
}

uint16_t adc1_get_battery(void)
{
    return adc_buf[1];
}

uint8_t adc1_overrun(void)
{
    /* ADC_SR bit 5 OVR: 1 = a result was lost */
    return ((ADC1->SR & (1U << 5)) != 0U) ? 1U : 0U;
}
