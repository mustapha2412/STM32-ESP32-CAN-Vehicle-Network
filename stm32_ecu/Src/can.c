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

uint8_t can1_filter_accept_all(void)
{
    uint8_t ok = 1U;

    /* 1. Filter setup mode: FINIT = 1 (CAN_FMR bit 0) */
    CAN1->FMR |= (1U << 0);

    /* 2. Bank 0 off while we change it (CAN_FA1R bit 0 = 0) */
    CAN1->FA1R &= ~(1U << 0);

    /* 3. Bank 0 settings (bit 0 of each register = bank 0) */
    CAN1->FM1R  &= ~(1U << 0);     /* mask mode (not list mode)    */
    CAN1->FS1R  |=  (1U << 0);     /* one 32-bit filter            */
    CAN1->FFA1R &= ~(1U << 0);     /* accepted messages -> FIFO 0  */

    /* 4. ID = 0 and mask = 0 -> no bit is checked -> accept all */
    CAN1->sFilterRegister[0].FR1 = 0U;    /* ID   */
    CAN1->sFilterRegister[0].FR2 = 0U;    /* mask */

    /* 5. Bank 0 on (CAN_FA1R bit 0 = 1) */
    CAN1->FA1R |= (1U << 0);

    /* 6. Leave filter setup mode: FINIT = 0 -> filters start working */
    CAN1->FMR &= ~(1U << 0);

    /* 7. Read back the settings */
    if (((CAN1->FA1R  & (1U << 0)) == 0U) ||   /* bank 0 must be on     */
        ((CAN1->FS1R  & (1U << 0)) == 0U) ||   /* must be 32-bit        */
        ((CAN1->FM1R  & (1U << 0)) != 0U) ||   /* must be mask mode     */
        ((CAN1->FFA1R & (1U << 0)) != 0U) ||   /* must go to FIFO 0     */
        (CAN1->sFilterRegister[0].FR2 != 0U))  /* mask must be 0        */
    {
        ok = 0U;
    }

    return ok;
}

uint8_t can1_start(void)
{
    uint32_t timeout = CAN_INIT_TIMEOUT;
    uint8_t  result  = 1U;

    /* 1. Ask: leave setup mode (INRQ = 0) */
    CAN1->MCR &= ~(1U << 0);

    /* 2. Wait for the answer: INAK = 0 (setup mode left).
     *    The controller first waits for a quiet bus (11 recessive bits). */
    while (((CAN1->MSR & (1U << 0)) != 0U) && (result == 1U))
    {
        timeout--;
        if (timeout == 0U)
        {
            result = 0U;        /* still in setup mode -> give up */
        }
    }

    return result;
}
