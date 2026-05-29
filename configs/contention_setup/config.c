/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) Bao Project and Contributors. All rights reserved.
 */


#include <config.h>

/**
 * The configuration itself is a struct config that MUST be named config.
 */
struct config config = {
    
    /**
     * This macro must be always placed in the config struct, to initialize,
     * configuration independent fields.
     */
    CONFIG_HEADER

    /**
     * This defines an array of shared memory objects that may be associated
     * with inter-partition communication objects in the VM platform definition
     * below using the shared memory object ID, ie, its index in the list.
     */
    .shmemlist_size = 0,
    .shmemlist = (struct shmem[]) {
        [0] = {.base = 0x317FF000,
               .size = 0x1000,}
    },

    .hyp = {
        .relocate = true,
        .base_addr = 0x31780000
    },

    /**
     * This configuration has 4 VMs.
     */
    .vmlist_size = 4,
    .vmlist = (struct vm_config[]){
        {
            .image = VM_IMAGE_LOADED(0x32100000, 0x32100000, 0x200),       // zephyr w/embench workload
            .entry = 0x32100000,
            .cpu_affinity = 8,

            .platform = {
                .cpu_num = 1,
                .region_num = 1,
                .regions =  (struct vm_mem_region[]) {
                    {
                        .base = 0x32100000,
                        .size = 0x0009FFFF
                    }
                },

                .dev_num = 0,
                .devs =  (struct vm_dev_region[]) {
                    {   
                        /* LINFlexD 0 */
                        .pa = 0x40170000,
                        .va = 0x40170000,
                        .size = 0x10000,
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) {244}  
                    },
                    {   
                        /* SIUL2_0 */
                        .pa = 0x40520000,
                        .va = 0x40520000,
                        .size = 0x1800
                    },
                    {   
                        /* MC_CGM_0 - Uart clock */
                        .pa = 0x40030000,
                        .va = 0x40030000,
                        .size = 0x500
                    }
                },

                .ipc_num = 0,
                .ipcs = (struct ipc[]) {
                    {
                        .base = 0x317FF000,
                        .size = 0x1000,
                        .shmem_id = 0,
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) {42}
                    }
                },

                .arch = {
                    .gic = {
                        .gicc_addr = 0x2C000000,
                        .gicd_addr = 0x47800000,
                        .gicr_addr = 0x47900000
                    }
                }
            },

        },
        {
            .image = VM_IMAGE_LOADED(0x321A0000, 0x321A0000, 0x200),    // Interferer
            .entry = 0x321A0000,
            .cpu_affinity = 4,

            .mem_throth = {
                .budget = 250,  // from 250 to 13000
                .period_us = 8
            },

            .platform = {
                .cpu_num = 1,
                .region_num = 1,
                .regions =  (struct vm_mem_region[]) {
                    {
                        .base = 0x321A0000,
                        .size = 0x0000FFFF
                    }
                },

                .dev_num = 0,
                .devs =  (struct vm_dev_region[]) {
                    {   
                        /* LINFlexD 0 */
                        .pa = 0x40170000,
                        .va = 0x40170000,
                        .size = 0x10000,
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) {244}  
                    },
                    {   
                        /* SIUL2_0 */
                        .pa = 0x40520000,
                        .va = 0x40520000,
                        .size = 0x1800
                    },
                    {   
                        /* MC_CGM_0 */
                        .pa = 0x40030000,
                        .va = 0x40030000,
                        .size = 0x500
                    }
                },

                .ipc_num = 0,
                .ipcs = (struct ipc[]) {
                    {
                        .base = 0x317FF000,
                        .size = 0x1000,
                        .shmem_id = 0,
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) {112}
                    }
                },

                .arch = {
                    .gic = {
                        .gicc_addr = 0x2C000000,
                        .gicd_addr = 0x47800000,
                        .gicr_addr = 0x47900000
                    }
                }
            },
        },
        {
            .image = VM_IMAGE_LOADED(0x321B0000, 0x321B0000, 0x200),    // Interferer
            .entry = 0x321B0000,
            .cpu_affinity = 2,

            .mem_throth = {
                .budget = 250,  // from 250 to 13000
                .period_us = 8
            },

            .platform = {
                .cpu_num = 1,
                .region_num = 1,
                .regions =  (struct vm_mem_region[]) {
                    {
                        .base = 0x321B0000,
                        .size = 0x0000FFFF
                    }
                },

                .dev_num = 0,
                .devs =  (struct vm_dev_region[]) {
                    {   
                        /* LINFlexD 0 */
                        .pa = 0x40170000,
                        .va = 0x40170000,
                        .size = 0x10000,
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) {244}  
                    },
                    {   
                        /* SIUL2_0 */
                        .pa = 0x40520000,
                        .va = 0x40520000,
                        .size = 0x1800
                    },
                    {   
                        /* MC_CGM_0 */
                        .pa = 0x40030000,
                        .va = 0x40030000,
                        .size = 0x500
                    }
                },

                .ipc_num = 0,
                .ipcs = (struct ipc[]) {
                    {
                        .base = 0x317FF000,
                        .size = 0x1000,
                        .shmem_id = 0,
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) {112}
                    }
                },

                .arch = {
                    .gic = {
                        .gicc_addr = 0x2C000000,
                        .gicd_addr = 0x47800000,
                        .gicr_addr = 0x47900000
                    }
                }
            },
        },
        {
            .image = VM_IMAGE_LOADED(0x321C0000, 0x321C0000, 0x200),    // Interferer
            .entry = 0x321C0000,
            .cpu_affinity = 1,

            .mem_throth = {
                .budget = 250,  // from 250 to 13000
                .period_us = 8
            },

            .platform = {
                .cpu_num = 1,
                .region_num = 1,
                .regions =  (struct vm_mem_region[]) {
                    {
                        .base = 0x321C0000,
                        .size = 0x0000FFFF
                    }
                },

                .dev_num = 0,
                .devs =  (struct vm_dev_region[]) {
                    {   
                        // LINFlexD 9
                        .pa = 0x42980000,
                        .va = 0x42980000,
                        .size = 0x10000,
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) {253}
                    },
                    {   
                        // SIUL2_5
                        .pa = 0x42D20000,
                        .va = 0x42D20000,
                        .size = 0xFFFF
                    },
                    {   
                        // MC_CGM_5 
                        .pa = 0x42830000,
                        .va = 0x42830000,
                        .size = 0x500
                    }
                },

                .ipc_num = 0,
                .ipcs = (struct ipc[]) {
                    {
                        .base = 0x317FF000,
                        .size = 0x1000,
                        .shmem_id = 0,
                        .interrupt_num = 1,
                        .interrupts = (irqid_t[]) {112}
                    }
                },

                .arch = {
                    .gic = {
                        .gicc_addr = 0x2C000000,
                        .gicd_addr = 0x47800000,
                        .gicr_addr = 0x47900000
                    }
                }
            },
        },
    },
};
