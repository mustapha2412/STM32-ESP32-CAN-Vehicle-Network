/* ============================================================
 * can.c
 * CAN1 (bxCAN) driver. Registers: RM0090 chapter 32.
 * Pins: PD0 = CAN1_RX, PD1 = CAN1_TX (AF9, DS8626 Table 9).
 * ============================================================ */

#include "stm32f407xx.h"   /* registers: RCC, GPIOD, CAN1 */
#include "ecu_config.h"    /* CAN settings                 */
#include "can.h"

/* ---------- private ---------- */

/* Connect CAN1 to PD0 (RX) and PD1 (TX).
 * RX gets a pull-up so it reads 1 ("silent bus") when nothing drives it. */
static void can1_pins_init(void)
{
    /* 1. GPIOD clock on (RCC_AHB1ENR bit 3) */
    RCC->AHB1ENR |= (1U << 3);

    /* 2. PD0 and PD1 in alternate function mode: MODER = 10
     *    PD0 -> bits 1:0, PD1 -> bits 3:2 */
    GPIOD->MODER &= ~((3U << 0) | (3U << 2));
    GPIOD->MODER |=   (2U << 0) | (2U << 2);

    /* 3. Choose AF9 (CAN1) in AFRL: PD0 -> bits 3:0, PD1 -> bits 7:4 */
    GPIOD->AFR[0] &= ~((0xFU << 0) | (0xFU << 4));
    GPIOD->AFR[0] |=   (9U << 0) | (9U << 4);

    /* 4. Pull-up on PD0 (RX): PUPDR bits 1:0 = 01 */
    GPIOD->PUPDR &= ~(3U << 0);
    GPIOD->PUPDR |=  (1U << 0);
}

/* ---------- public ---------- */

uint8_t can1_enter_init(void)
{
    uint32_t timeout = CAN_INIT_TIMEOUT;
    uint8_t  result  = 1U;

    /* 1. Power: CAN1 clock on (RCC_APB1ENR bit 25) */
    RCC->APB1ENR |= (1U << 25);

    /* 2. Pins: PD0 = RX (pull-up), PD1 = TX */
    can1_pins_init();

    /* 3. Ask: wake up (SLEEP = 0) and go to setup mode (INRQ = 1) */
    CAN1->MCR &= ~(1U << 1);    /* SLEEP = 0 */
    CAN1->MCR |=  (1U << 0);    /* INRQ  = 1 */

    /* 4. Wait for the answer in MSR: INAK = 1 and SLAK = 0 */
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
     *    The controller first waits for a quiet bus (11 recessive bits
     *    seen on RX) -> RX must read 1, hence the pull-up on PD0. */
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

uint8_t can1_send(const can_msg_t *msg)
{
    uint32_t timeout = CAN_TX_TIMEOUT;
    uint8_t  result  = 1U;
    uint8_t  b[8]    = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};
    uint8_t  i;

    /* 0. Check the message: 11-bit ID, at most 8 bytes */
    if ((msg->id > 0x7FFU) || (msg->len > 8U))
    {
        result = 0U;
    }

    /* 1. Is mailbox 0 empty? (CAN_TSR bit 26 TME0 = 1) */
    if ((result == 1U) && ((CAN1->TSR & (1U << 26)) == 0U))
    {
        result = 0U;                    /* busy -> don't overwrite it */
    }

    if (result == 1U)
    {
        /* 2a. ID at bits 31:21, IDE = 0 (standard), RTR = 0 (data),
         *     TXRQ = 0 for now (we ring the bell at the end)          */
        CAN1->sTxMailBox[0].TIR = ((uint32_t)msg->id << 21);

        /* 2b. Length: DLC bits 3:0 */
        CAN1->sTxMailBox[0].TDTR = (uint32_t)msg->len;

        /* 2c. Data: copy the used bytes, unused ones stay 0 */
        for (i = 0U; i < msg->len; i++)
        {
            b[i] = msg->data[i];
        }
        CAN1->sTxMailBox[0].TDLR = ((uint32_t)b[3] << 24) | ((uint32_t)b[2] << 16) |
                                   ((uint32_t)b[1] << 8)  |  (uint32_t)b[0];
        CAN1->sTxMailBox[0].TDHR = ((uint32_t)b[7] << 24) | ((uint32_t)b[6] << 16) |
                                   ((uint32_t)b[5] << 8)  |  (uint32_t)b[4];

        /* 3. Ring the bell: TXRQ = 1 (TI0R bit 0) -> send now */
        CAN1->sTxMailBox[0].TIR |= (1U << 0);

        /* 4. Wait for the receipt: RQCP0 = 1 (TSR bit 0) */
        while (((CAN1->TSR & (1U << 0)) == 0U) && (result == 1U))
        {
            timeout--;
            if (timeout == 0U)
            {
                result = 0U;            /* never finished */
            }
        }

        /* 5. Finished: was it OK? (TXOK0 = TSR bit 1) */
        if ((result == 1U) && ((CAN1->TSR & (1U << 1)) == 0U))
        {
            result = 0U;                /* finished, but with an error */
        }

        /* 6. Clear the receipt: write 1 to RQCP0 (write 1 to clear) */
        CAN1->TSR = (1U << 0);
    }

    return result;
}

uint8_t can1_receive(can_msg_t *msg)
{
    uint8_t  result = 0U;
    uint32_t rir;
    uint32_t rdtr;
    uint32_t rdlr;
    uint32_t rdhr;
    uint8_t  i;

    /* 1. Anything waiting? FMP0 = RF0R bits 1:0 = number of messages */
    if ((CAN1->RF0R & 3U) != 0U)
    {
        /* 2. Read the first (oldest) message: all 4 registers FIRST */
        rir  = CAN1->sFIFOMailBox[0].RIR;     /* ID                */
        rdtr = CAN1->sFIFOMailBox[0].RDTR;    /* length (DLC), FMI */
        rdlr = CAN1->sFIFOMailBox[0].RDLR;    /* bytes 0..3        */
        rdhr = CAN1->sFIFOMailBox[0].RDHR;    /* bytes 4..7        */

        /* 3. "Next!": RFOM0 = 1 (RF0R bit 5) releases this message.
         *    Use '=' : FULL0/FOVR0 are cleared by writing 1, so '|='
         *    could clear them by accident. */
        CAN1->RF0R = (1U << 5);

        /* 4. Unpack. Standard ID only (IDE = 0) for now. */
        msg->id  = (uint16_t)((rir >> 21) & 0x7FFU);   /* ID: bits 31:21 */
        msg->len = (uint8_t)(rdtr & 0xFU);             /* DLC: bits 3:0  */
        if (msg->len > 8U)
        {
            msg->len = 8U;                              /* DLC 9..15 = 8 bytes */
        }

        for (i = 0U; i < 4U; i++)
        {
            msg->data[i]      = (uint8_t)((rdlr >> (8U * i)) & 0xFFU);   /* bytes 0..3 */
            msg->data[i + 4U] = (uint8_t)((rdhr >> (8U * i)) & 0xFFU);   /* bytes 4..7 */
        }

        result = 1U;
    }

    return result;
}
