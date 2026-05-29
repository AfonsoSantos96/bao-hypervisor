/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) Bao Project and Contributors. All rights reserved.
 */

#include <platform.h>

struct platform platform = {

    .cpu_num = 4,
    .region_num = 1,
    .regions =  (struct mem_region[]) {
        {
            // DRAM, 0MB-1MB
            .base = 0x31780000,        // SRAM0
            .size = 0x107FFFF
        }
    },

    .console = {
    //    .base = 0x40170000          // Linflexd_0
        .base = 0x42980000          // Linflexd_9
    },

    .arch = {

        .clusters =  {
            .num = 1,
            .core_num = (size_t[]) {4}
        },

        .gic = {
            .gicd_addr = 0x47800000,
            .gicr_addr = 0x47900000,
            .maintenance_id = 25            //TBD
        },

        .generic_timer = {
            .base_addr = 0x44820000,     //TBD
            .fixed_freq = 8000000,
            // .fixed_freq = 8400000,
            // .timer_irq_num = 30         // Non-secure physical timer interrupt
            // .timer_irq_num = 27         // Virtual timer interrupt
            .timer_irq_num = 26,         // Hypervisor timer interrupt
        },

        .events = {
            .events_irq_offset = 23     // PMU_irq
        }
    }

};
