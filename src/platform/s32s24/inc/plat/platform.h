// #ifndef PLAT_H
// #define PLAT_H

// #define PLAT_MEM_BASE 0x317C0000
// #define PLAT_MEM_SIZE 0x00100000

// #define PLAT_GENERIC_TIMER_CNTCTL_BASE  (0x136B0000)//0x40030000)//(0xaa430000ull)

// #define PLAT_GICD_BASE_ADDR (0x50800000)
// #define PLAT_GICR_BASE_ADDR (0x50900000)

// #define UART_IRQ_ID 205 //LinflexD4

// #endif

/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) Bao Project and Contributors. All rights reserved.
 */

#ifndef __PLAT_PLATFORM_H__
#define __PLAT_PLATFORM_H__

#include <drivers/linflexd_uart.h>

#define PLAT_TIMER_FREQ (10000000ull) //10 MHz

#endif