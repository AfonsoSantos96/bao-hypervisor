/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) Bao Project and Contributors. All rights reserved.
 */

#ifndef REDUNDANCY_H
#define REDUNDANCY_H

#include <hypercall.h>
#include <cpu.h>
#include <string.h>
#include <config.h>
#include <sched.h>
#include <objpool.h>
#include <voter.h>
#include <timer.h>

// #include <arch/timer.h>
// #define SCHED_RESET_CNT_VALUE 0xFFB46300    //0xFFB462F1    1 checkpoint
// #define SCHED_RESET_CNT_VALUE 0xFFF10000      // 5 checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFF0E096      // 5 checkpoints      ST_RETIRED
// #define SCHED_RESET_CNT_VALUE 0xFFF90000      // 10 checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFF00000      // PC_WRITE_RETIRED

/************ BAREMETAL *************/
// #define SCHED_RESET_CNT_VALUE 0xFFFFF000        // BAREMETAL WITH FI SCRIPT
/************************************/


// #define SCHED_RESET_CNT_VALUE 0xF0000000    // CPU_CYCLE_EVENT  OR  PC_WRITE_RETIRED

// #define SCHED_RESET_CNT_VALUE 0xFFFB0000        // 0x4BD472     CORRIGIR O RECOVER DA STACK      ST_RETIRED
// #define SCHED_RESET_CNT_VALUE 0xFFFF0000     // PC_WRITE_RETIRED


/************ MIBENCH *************/
// #define SCHED_RESET_CNT_VALUE 0xFFF10000 
// #define SCHED_RESET_CNT_VALUE 0xFFFB0000     // 15 checks

/*************************/

/*
#define SCHED_RESET_CNT_VALUE 0xFFF00000
#define SCHED_RESET_CNT_VALUE 0xFF000000
*/
#define PMU_INT_ID          23

#define PMOVSR_CNT_MSK      0xF
#define PMOVSR_CNT_OFF      0x1

#define PMCR_ENABLE         0x1
#define PMCR_RESET          0x2
#define PMN_CNT_ENABLE(counter)     (1<<counter)
#define PMN_CNT_DISABLE(counter)    (1<<counter)
#define NSH_BIT_OFF         27
#define SP_OFFSET_REG       ((sizeof(cpu()->vcpu->regs.x)/sizeof(long))-2)

// #define SCHED_RESET_CNT_VALUE 0xFFFFB000
#define SCHED_RESET_CNT_VALUE 0x0
// #define SCHED_RESET_CNT_VALUE 0xFFFFF800
// #define SCHED_RESET_CNT_VALUE 0xFFFFF000
// #define SCHED_RESET_CNT_VALUE 0xFFFF6000
// #define SCHED_RESET_CNT_VALUE 0xFFFF0000
// #define SCHED_RESET_CNT_VALUE 0xFFF80000
// #define SCHED_RESET_CNT_VALUE 0xFFC0A000

    // Bitcnts SMALL                     PMU event counter for each test - 0x32 
// #define SCHED_RESET_CNT_VALUE 0x0
// #define SCHED_RESET_CNT_VALUE 0xFFFF0000
// #define SCHED_RESET_CNT_VALUE 0xFFFB5000
// #define SCHED_RESET_CNT_VALUE 0xFFF80000
// #define SCHED_RESET_CNT_VALUE 0xFFF50000
// #define SCHED_RESET_CNT_VALUE 0xFFFF5000

    // Bitcnts LARGE                     PMU event counter for each test - 0x64 
// #define SCHED_RESET_CNT_VALUE 0x0
// #define SCHED_RESET_CNT_VALUE 0xFFFF0000
// #define SCHED_RESET_CNT_VALUE 0xFFFB5000
// #define SCHED_RESET_CNT_VALUE 0xFFF80000
// #define SCHED_RESET_CNT_VALUE 0xFFF50000
// #define SCHED_RESET_CNT_VALUE 0xFFFF5000

    // SusanC small                      PMU event counter for each test - 0x21E47
// #define SCHED_RESET_CNT_VALUE 0x0
// #define SCHED_RESET_CNT_VALUE 0xFFFF4B3D        // 90 Checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFF938B        // 150 Checkpoints 
// #define SCHED_RESET_CNT_VALUE 0xFFFFB288        // 210 Checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFFD288        // 357 Checkpoints

    // SusanC large                      PMU event counter for each test - 0x2A0C13
// #define SCHED_RESET_CNT_VALUE 0
// #define SCHED_RESET_CNT_VALUE 0xFFF1FB00        // 89 Checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFB5000        // 269 Checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFCA000   // 373 Checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFD0000        // 420 Checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFE5000        // 747 Checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFE7000        // 807 Checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFF0000        // 1261 Checkpoints

    // SusanE small   (3.43 ms)          PMU event counter for each test - 0x0001AA20 
// #define SCHED_RESET_CNT_VALUE 0x0
// #define SCHED_RESET_CNT_VALUE 0xFFFF2AEF        //  Checkpoints   (at each 1.71ms)
// #define SCHED_RESET_CNT_VALUE 0xFFFF71F5        //  Checkpoints   (at each 1.43ms)
// #define SCHED_RESET_CNT_VALUE 0xFFFF9577        //  Checkpoints   (at each 0.85ms)
// #define SCHED_RESET_CNT_VALUE 0xFFFFB8FA        //  Checkpoints   (at each 0.57ms)
// #define SCHED_RESET_CNT_VALUE 0xFFFFB900

    // SusanE large   (92.34 ms)         PMU event counter for each test - 0x003F8CDD 
// #define SCHED_RESET_CNT_VALUE 0x0
// #define SCHED_RESET_CNT_VALUE 0xFFC07322     // 4 checkpoints in each
// #define SCHED_RESET_CNT_VALUE 0xFFF01CC8     // 6
// #define SCHED_RESET_CNT_VALUE 0xFFF80E64     // 8
// #define SCHED_RESET_CNT_VALUE 0xFFF9A51D     // 10
// #define SCHED_RESET_CNT_VALUE 0xFFFD753E        // 25   (3.6ms)
// #define SCHED_RESET_CNT_VALUE 0xFFFDF000        // 30   (3ms)
// #define SCHED_RESET_CNT_VALUE 0xFFFF0000        // 63   (1.46ms)
// #define SCHED_RESET_CNT_VALUE 0xFFFFA000        // 169   (0.54ms)
// #define SCHED_RESET_CNT_VALUE 0xFFFF4000        //    (ms)
// #define SCHED_RESET_CNT_VALUE 0xFFFE9E60        //  Checkpoints   (at each 2ms)

    // SusanS small  (71.4 ms)           PMU event counter for each test - 0x0817405 
// #define SCHED_RESET_CNT_VALUE 0x0
// #define SCHED_RESET_CNT_VALUE 0xFFF90000        // 554 Checkpoints     - 18 Checks
// #define SCHED_RESET_CNT_VALUE 0xFFFA0000        // 647 Checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFD0000        // 1294 Checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFE0000        // 1941 Checkpoints

    // SusanS large  (1091.58 ms)        PMU event counter for each test - 0x07BE18BA        (3.28min)
// #define SCHED_RESET_CNT_VALUE 0x0
// #define SCHED_RESET_CNT_VALUE 0xFFFC5CF5        // 544 Checkpoints   (at each 2ms)
// #define SCHED_RESET_CNT_VALUE 0xFFFD460A        // 726 Checkpoints   (at each 1.5ms)
// #define SCHED_RESET_CNT_VALUE 0xFFFDAB09        // 849 Checkpoints   (at each 1.25ms)
// #define SCHED_RESET_CNT_VALUE 0xFFFF1774        // 2181 Checkpoints  (at each 0.5ms)

    // QSort_small                       PMU event counter for each test - 0x68FD8 
// #define SCHED_RESET_CNT_VALUE 0
// #define SCHED_RESET_CNT_VALUE 0xFF9D91E1        // 3 checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFF3000        // 242 checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFC0000        // 242 checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFF6000        // 315 checkpoints  -  0.35%
// #define SCHED_RESET_CNT_VALUE 0xFFFFA000        //  checkpoints  -  0.35%
// #define SCHED_RESET_CNT_VALUE 0xFFFFF000        // 3160 checkpoints - 3.24%
// #define SCHED_RESET_CNT_VALUE 0xFFFF9000        // 3160 checkpoints - 3.24%
// #define SCHED_RESET_CNT_VALUE 0xFFFFF200        // 3611 checkpoints - 3.68%
// #define SCHED_RESET_CNT_VALUE 0xFFFFF900

    // QSort Large                       PMU event counter for each test - 0x1AB403 
// #define SCHED_RESET_CNT_VALUE 0xFF000050


//////////#define SCHED_RESET_CNT_VALUE 0xFFFF3AF0        //  Checkpoints   (at each 1.71ms)
// #define SCHED_RESET_CNT_VALUE 0xFFFB5000        // 10 Checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFE55FF        // 30 Checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFF71FE        // 90 Checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFFAACB        // 150 Checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFFD000
//////////////#define SCHED_RESET_CNT_VALUE 0xFFFFCABF        // 240 Checkpoints
//////////////#define SCHED_RESET_CNT_VALUE 0xFFFFCAC0        // 240 Checkpoints
// #define SCHED_RESET_CNT_VALUE 0xFFFFEAB0        // 599 Checkpoints

#define PMU_SCHED_EVENT           ST_RETIRED//PC_WRITE_RETIRED
#define PMU_HYP_EVENT             CPU_CYCLE_EVENT

#define ST_RETIRED              0x07    // 1st Option
#define PC_WRITE_RETIRED        0x0C    // MAYBE - 2nd Option      0xFFFF0000   140 checks - 23 vcpu checks  (11, 2, 8)
#define LD_RETIRED              0x06    // MAYBE - 3rd/4th Option  0xFFF80000   35  checks - 7  vcpu checks  (7, 7, 7)
#define BR_IMMED_RETIRED        0x0D    // MAYBE - 3rd Option      0xFFF80000   17  checks - 4  vcpu checks  (4, 4, 4)

#define INST_RETIRED            0x08    // Nope -  Reserve

/***************** Failed PMU Events ******************/
////#define BR_MIS_PRED             0x10    // Nope
// #define CPU_CYCLE_EVENT         0x11    // Nope
// #define BR_PRED                 0x12    // Nope
// #define INST_SPEC               0x1B    // Nope
// #define BR_RETIRED              0x21    // Nope
// #define KITE_COND_BR_RETIRED    0xD5    // Nope   // Conditional branch executed
// #define KITE_VSCTLR_CHANGED     0xD9    // Nope   // Instruction architecturally executed, MCR to VSCTLR
/******************************************************/

#define PMU_ENABLE  (sysreg_pmcr_el2_write(PMCR_ENABLE))
#define PMU_DISABLE (sysreg_pmcr_el2_write(!PMCR_ENABLE))
#define PMU_CYCLE_COUNTER_ENABLE(cnt, event)                                          \
            sysreg_pmselr_el2_write(cnt);                                      \
            (sysreg_pmxevtyper_el2_write((1<<NSH_BIT_OFF)|event));
#define PMU_COUNTER_START(cnt)  (sysreg_pmcntenset_el2_write(PMN_CNT_ENABLE(cnt)))
#define PMU_COUNTER_STOP(cnt)   (sysreg_pmcntenclr_el2_write(PMN_CNT_DISABLE(cnt)))

#define _PMU_COUNTER_WRITE(cnt, value)  (sysreg_pmevcntr##cnt##_el2_write(value))
#define PMU_COUNTER_WRITE(cnt, value)   _PMU_COUNTER_WRITE(cnt, value)

#define PMU_ENABLE_INTERRUPT(cnt)   (sysreg_pmintenset_el2_write(PMN_CNT_ENABLE(cnt)))
#define PMU_CLEAR_OVFW_BIT(cnt) (sysreg_pmovsr_el2_write(1<<cnt))
#define PMU_GET_CNT_INTERRUPT(val)  ((val & PMOVSR_CNT_MSK))

long redundancy_routine(struct cpu_msg* msg, bool elegible_voter);
void redundancy_abort(struct vcpu* vcpu, struct cpu_msg* msg);
void redundancy_set_device(struct vm* vm, struct vm_dev_region* dev);
bool generic_device_driver(struct vcpu *vcpu, struct emul_access *access);

long find_majority(unsigned long *dev_values, unsigned long size);

#endif /* REDUNDANCY_H */
