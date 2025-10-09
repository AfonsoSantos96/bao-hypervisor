/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) Bao Project and Contributors. All rights reserved.
 */

#include <vmm.h>
#include <arch/sysregs.h>
#include <interrupts.h>
#include <vtimer.h>
#include <config.h>

void vmm_arch_init()
{
    vmm_arch_profile_init();

    uint64_t hcr = HCR_VM_BIT | HCR_RW_BIT | HCR_IMO_BIT | HCR_FMO_BIT | HCR_TSC_BIT | HCR_APK_BIT |
        HCR_API_BIT;

    sysreg_hcr_el2_write(hcr);

    sysreg_cptr_el2_write(0);

    interrupts_set_shared(VTIMER_IRQ_ID);

    if(config.redundancy == true){
        for (size_t i = 0; i < config.vmlist[0].platform.dev_num; i++){
            if (config.vmlist[0].platform.devs[i].interrupt_num > 0)
                for (size_t j = 0; j<config.vmlist[0].platform.devs[i].interrupt_num; j++)
                    interrupts_set_shared(config.vmlist[0].platform.devs[i].interrupts[i]);
        }
    }
}
