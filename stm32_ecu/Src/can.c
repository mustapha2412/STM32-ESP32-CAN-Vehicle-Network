/*
 * can.c
 *
 *  Created on: Dec 11, 2026
 *      Author: USER
 */


/* ============================================================
 * can.c
 * CAN1 (bxCAN) driver. Registers: RM0090 chapter 32.
 * ============================================================ */

#include "stm32f407xx.h"   /* registers: RCC, CAN1 */
#include "ecu_config.h"    /* CAN_INIT_TIMEOUT      */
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
