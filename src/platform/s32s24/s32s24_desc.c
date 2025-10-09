// #include <psi5s_uart.h>
// #include <linflexd_uart.h>

// //struct Psi5s_Uart *uart  = /*(LINFlexD_Type*)*/ (void*) 0x402BC000;    //Linflexd2

// struct Psi5s_Uart *uart  = /*(LINFlexD_Type*)*/ (void*) 0x44104000;    //Linflexd4

// //LINFlex_1	0x401CC000	    DONE!
// //LINFlex_2	0x402BC000	    DONE!
// //LINFlex_3	0x44030000      DONE!
// //LINFlex_4	0x44104000      DONE!
// //LINFlex_5	0x44108000      DONE!

// struct LINFlexD{
//     uint32_t LINCR1;          /**< LIN Control Register 1, offset: 0x0 */
//     uint32_t LINIER;          /**< LIN Interrupt Enable Register, offset: 0x4 */
//     uint32_t LINSR;           /**< LIN Status Register, offset: 0x8 */
//     uint32_t LINESR;          /**< LIN Error Status Register, offset: 0xC */
//     uint32_t UARTCR;          /**< UART Mode Control Register, offset: 0x10 */
//     uint32_t UARTSR;          /**< UART Mode Status Register, offset: 0x14 */
//     uint32_t LINTCSR;         /**< LIN Time-Out Control Status Register, offset: 0x18 */
//     uint32_t LINOCR;          /**< LIN Output Compare Register, offset: 0x1C */
//     uint32_t LINTOCR;         /**< LIN Time-Out Control Register, offset: 0x20 */
//     uint32_t LINFBRR;         /**< LIN Fractional Baud Rate Register, offset: 0x24 */
//     uint32_t LINIBRR;         /**< LIN Integer Baud Rate Register, offset: 0x28 */
//     uint32_t LINCFR;          /**< LIN Checksum Field Register, offset: 0x2C */
//     uint32_t LINCR2;          /**< LIN Control Register 2, offset: 0x30 */
//     uint32_t BIDR;            /**< Buffer Identifier Register, offset: 0x34 */
//     uint32_t BDRL;            /**< Buffer Data Register Least Significant, offset: 0x38 */
//     uint32_t BDRM;            /**< Buffer Data Register Most Significant, offset: 0x3C */
//     uint8_t RESERVED_0[12];
//     uint32_t GCR;             /**< Global Control Register, offset: 0x4C */
//     uint32_t UARTPTO;         /**< UART Preset Timeout Register, offset: 0x50 */
//     uint32_t UARTCTO;         /**< UART Current Timeout Register, offset: 0x54 */
//     uint32_t DMATXE;          /**< DMA Tx Enable Register, offset: 0x58 */
//     uint32_t DMARXE;          /**< DMA Rx Enable Register, offset: 0x5C */
// };

// void uart_init(void)
// {
//     psi5_uart_init(uart);
//     psi5_uart_enable(uart);

//     return;
// }

// void uart_putc(char c)
// {
//     psi5_uart_putc(uart, c);
// }

// char uart_getchar(void)
// {
//     return psi5_uart_getc(uart);
// }

// void uart_enable_rxirq(){

// }

// void uart_clear_rxirq(){
//     struct LINFlexD *temp = (void*) 0x44104000;
//     //while(!(temp->UARTSR & 0x200));
//     unsigned char data = temp->BDRM;
//     temp->UARTSR |= 4;
// }


/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) Bao Project and Contributors. All rights reserved.
 */

#include <platform.h>

struct platform platform = {

    .cpu_num = 2,
    .cpu_master_fixed = true,
    .cpu_master = 0,

    .region_num = 1,
    .regions =  (struct mem_region[]) {
        {
            // DRAM, 0MB-1MB
            .base = 0x34500000,        // SRAM0             0x34800000
            .size = 0x00AFFFFF
        }
    },

    .console = {
//        .base = 0x40170000          // Linflexd_0
        .base = 0x401CC000//0x42980000          // Linflexd_9
    },

    .arch = {
        
        .clusters =  {
            .num = 1,
            .core_num = (size_t[]) {2}
        },

        .gic = {
            .gicd_addr = 0x50800000,//0x47800000,
            .gicr_addr = 0x50900000,//0x47900000,
            .maintenance_id = 25            //TBD
        },

        .generic_timer = {
            .base_addr = 0x44820000     //TBD
        }
    }

};
