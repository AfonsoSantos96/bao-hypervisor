/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) Bao Project and Contributors. All rights reserved.
 */

#include <hypercall.h>
#include <cpu.h>
#include <vm.h>
#include <ipc.h>
#include <redundancy.h>
#include <fault_inj.h>

long int hypercall(unsigned long id)
{
    long int ret = -HC_E_INVAL_ID;

    unsigned long ipc_id = vcpu_readreg(cpu()->vcpu, HYPCALL_ARG_REG(0));
    unsigned long arg1 = vcpu_readreg(cpu()->vcpu, HYPCALL_ARG_REG(1));
    unsigned long arg2 = vcpu_readreg(cpu()->vcpu, HYPCALL_ARG_REG(2));

    switch (id) {
        case HC_IPC:
            ret = ipc_hypercall(ipc_id, arg1, arg2);
            break;
        case HC_VMSTACK:
            if(!config.redundancy){
                ret = sched_hypercall();
                break;
            }
        case HC_REDUNDANCY:
            ret = redundancy_routine(NULL, true);
            break;
        case HC_MONITOR:
            fault_inj_report_print(cpu()->id, cpu()->vcpu);
            while(1);
            // SCHED_COUNTER_START;
            break;
        default:
            WARNING("Unknown hypercall id %d", id);
    }

    return ret;
}
