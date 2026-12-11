/* ============================================================
 * can.c
 * CAN1 (bxCAN) driver. Registers: RM0090 chapter 32.
 * ============================================================ */

#include "stm32f407xx.h"   /* registers: RCC, CAN1 */
#include "ecu_config.h"    /* CAN settings          */
#include "can.h"

uint8_t can1_enter_init(void)
{
    uint32_t timeout = CAN_INIT_TIMEOUT;
    uint8_t  result  = 1U;

    /* 1. Power: CAN1 clock on (RCC_APB1ENR bit 25) */
    RCC->APB1ENR |= (1U << 25);

    /* 2. Ask: wake up (SLEEP = 0) and go to setup mode (INRQ = 1) */
    CAN1->MCR &= ~(1U << 1);    /* SLEEP = 0 */
    CAN1->MCR |=  (1U << 0);    /* INRQ  = 1 */

    /* 3. Wait for the answer in MSR: INAK = 1 and SLAK = 0 */
    while ((((CAN1->MSR & (1U << 0)) == 0U) ||     /* not in setup yet */
            ((CAN1->MSR & (1U << 1)) != 0U)) &&    /* still asleep     */
           (result == 1U))
    {
        timeout--;
        if (timeout == 0U)
        {
            result = 0U;        /* no answer -> give up */
        }
    }

    return result;
}

uint8_t can1_set_bit_timing(void)
{
    uint32_t btr = 0U;

    /* 1. Build the value: register field = real value - 1 */
    btr |= ((CAN_PRESCALER - 1U) << 0);    /* BRP, bits 9:0   */
    btr |= ((CAN_BS1_TQ    - 1U) << 16);   /* TS1, bits 19:16 */
    btr |= ((CAN_BS2_TQ    - 1U) << 20);   /* TS2, bits 22:20 */
    btr |= ((CAN_SJW_TQ    - 1U) << 24);   /* SJW, bits 25:24 */

    if (CAN_SILENT_LOOPBACK == 1U)
    {
        btr |= (1U << 30);                 /* LBKM: loopback  */
        btr |= (1U << 31);                 /* SILM: silent    */
    }

    /* 2. Write it (only works in init mode) */
    CAN1->BTR = btr;

    /* 3. Read it back: did the controller accept it? */
    return (CAN1->BTR == btr) ? 1U : 0U;
}
