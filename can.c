#include "can.h"

static void can_start_init(CAN_TypeDef *can)
{
    can->MCR &= ~(1<<1);               // SLEEP = 0: wake up (CAN sleeps after reset)
    can->MCR |=  (1<<0);               // INRQ = 1: ask init mode (needed to change settings)
    while (!(can->MSR & (1<<0)));      // wait INAK = 1: init mode confirmed

    // BTR = bus speed. 500 kbit/s from APB1 = 42 MHz
    // 1 bit = 1 + BS1 + BS2 = 14 quanta, 1 quantum = BRP / 42 MHz
    // each field holds "value - 1"
    can->BTR = (0<<24)                 // SJW = 1
             | (1<<20)                 // BS2 = 2
             | (10<<16)                // BS1 = 11
             | (5<<0);                 // BRP = 6
}

static void can_end_init(CAN_TypeDef *can)
{
    can->MCR &= ~(1<<0);               // INRQ = 0: leave init mode
    while (can->MSR & (1<<0));         // wait INAK = 0: on the bus
                                       // needs 11 recessive bits on RX: stuck here = RX wiring
}

void can_config(void)
{
    // 1. Clocks
    RCC->AHB1ENR |= (1<<1) | (1<<3);   // GPIOB, GPIOD
    RCC->APB1ENR |= (1<<25) | (1<<26); // CAN1, CAN2 (CAN2 also needs CAN1's clock)

    // 2. Pins (AF9 = CAN)
    GPIOD->MODER  |= (2<<0) | (2<<2);        // PD0, PD1: alternate function
    GPIOD->AFR[0] |= (9<<0) | (9<<4);        // PD0 = CAN1_RX, PD1 = CAN1_TX
    GPIOB->MODER  |= (2<<24) | (2<<26);      // PB12, PB13: alternate function
    GPIOB->AFR[1] |= (9<<16) | (9<<20);      // PB12 = CAN2_RX, PB13 = CAN2_TX (AFR[1] = pins 8..15)

    //////// One wire test (remove with MCP2551) ////////
    GPIOD->OTYPER |= (1<<1);           // PD1 open-drain: can only pull to 0
    GPIOB->OTYPER |= (1<<13);          // PB13 open-drain: the 1 kOhm makes the 1
    /////////////////////////////////////////////////////

    // 3. Init mode
    can_start_init(CAN1);
    can_start_init(CAN2);

    // 4. Filters (all in CAN1 registers, even for CAN2)
    //    no active filter = all received frames thrown away
    CAN1->FMR  |=  (1<<0);             // FINIT = 1: edit filters
    CAN1->FMR  &= ~(0x3F<<8);          // clear CAN2SB
    CAN1->FMR  |=  (14<<8);            // CAN2SB = 14: filters 0..13 CAN1, 14..27 CAN2

    // filter 0 -> CAN1
    CAN1->FA1R  &= ~(1<<0);            // filter off while editing
    CAN1->FS1R  |=  (1<<0);            // 32-bit filter
    CAN1->FM1R  &= ~(1<<0);            // mask mode (not list mode)
    CAN1->FFA1R &= ~(1<<0);            // kept frames go to FIFO 0
    CAN1->sFilterRegister[0].FR1 = 0;  // ID to compare
    CAN1->sFilterRegister[0].FR2 = 0;  // mask: 1 = bit must match, 0 = don't care
                                       // mask = 0 -> accept all
    CAN1->FA1R  |=  (1<<0);            // filter on

    // filter 14 -> CAN2 (same settings)
    CAN1->FA1R  &= ~(1<<14);           // filter off while editing
    CAN1->FS1R  |=  (1<<14);           // 32-bit filter
    CAN1->FM1R  &= ~(1<<14);           // mask mode
    CAN1->FFA1R &= ~(1<<14);           // to FIFO 0
    CAN1->sFilterRegister[14].FR1 = 0; // ID = 0
    CAN1->sFilterRegister[14].FR2 = 0; // mask = 0: accept all
    CAN1->FA1R  |=  (1<<14);           // filter on

    CAN1->FMR  &= ~(1<<0);             // FINIT = 0: filters active

    // 5. Join the bus
    can_end_init(CAN1);
    can_end_init(CAN2);
}

int can_send(CAN_TypeDef *can, uint16_t id, uint8_t *data, uint8_t len)
{
    uint32_t low = 0, high = 0;
    int i;

    if (!(can->TSR & (1<<26)))         // TME0 = 0: mailbox 0 busy
        return 0;                      // don't wait, report it

    for (i = 0; i < len; i++)          // pack 8 bytes into two 32-bit values
    {
        if (i < 4) low  |= data[i] << (8*i);
        else       high |= data[i] << (8*(i-4));
    }

    can->sTxMailBox[0].TIR  = (id << 21);   // standard 11-bit ID sits in bits 31..21
    can->sTxMailBox[0].TDTR = len;          // DLC = number of bytes
    can->sTxMailBox[0].TDLR = low;          // bytes 0..3
    can->sTxMailBox[0].TDHR = high;         // bytes 4..7
    can->sTxMailBox[0].TIR |= (1<<0);       // TXRQ = 1: send
    return 1;
}

int can_receive(CAN_TypeDef *can, uint16_t *id, uint8_t *data, uint8_t *len)
{
    uint32_t low, high;
    int i;

    if ((can->RF0R & 3) == 0)          // FMP0 = frames waiting in FIFO 0
        return 0;                      // empty

    *id  = can->sFIFOMailBox[0].RIR >> 21;     // ID from bits 31..21
    *len = can->sFIFOMailBox[0].RDTR & 0xF;    // DLC = number of bytes
    low  = can->sFIFOMailBox[0].RDLR;          // bytes 0..3
    high = can->sFIFOMailBox[0].RDHR;          // bytes 4..7

    for (i = 0; i < 4; i++)            // unpack into 8 bytes
    {
        data[i]   = low  >> (8*i);
        data[i+4] = high >> (8*i);
    }

    can->RF0R |= (1<<5);               // RFOM0 = 1: release frame, next one moves up
    return 1;
}