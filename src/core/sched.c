/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) Bao Project and Contributors. All rights reserved.
 */

#include <sched.h>
#include <list.h>
#include <timer.h>
#include <objpool.h>
#include <config.h>
#include <vm.h>
#include <cpu.h>
#include <hypercall.h>
#include <redundancy.h>
#include <fault_inj.h>

/**********************************/
extern struct fault_report redundancy_report;
/**********************************/

void sched_init()
{

}

static inline timer_value_t sched_next_event_time(void) 
{
    // hardcoded 10 ms time slice
    return timer_arch_get_count();// + TIME_MS(10);
}

static void sched_timer_event_handler(struct timer_event *timer_event);

static void sched_set_next_timer_event(void)
{
    struct timer_event *timer_event = &cpu()->sched.timer_event;
    timer_value_t timer = sched_next_event_time();
    timer_event_set(timer_event, timer, sched_timer_event_handler);
    timer_event_add(timer_event);
}

static void sched_next(void) {
    node_t *next_node = list_pop(&cpu()->vcpu_list);
    list_push(&cpu()->vcpu_list, next_node);
    struct vcpu *vcpu = CONTAINER_OF(struct vcpu, cpu_vcpu_list_node, next_node);
    cpu()->next_vcpu = vcpu;
}

static void sched_timer_event_handler(struct timer_event *timer_event)
{
    (void)timer_event;

    sched_next();
}

void sched_yield()
{
    sched_timer_event_handler(NULL);
}

void pmu_irq()
{
    // PMU_DISABLE;
    PMU_COUNTER_STOP(SCHED_PMU_COUNTER);
    switch(PMU_GET_CNT_INTERRUPT(sysreg_pmovsr_el2_read()))
    {
        case (1<<SCHED_PMU_COUNTER):
            PMU_CLEAR_OVFW_BIT(SCHED_PMU_COUNTER);
            redundancy_routine(NULL, true);
            break;
        case (1<<FI_PMU_COUNTER):
            PMU_CLEAR_OVFW_BIT(FI_PMU_COUNTER);
            PMU_COUNTER_WRITE(FI_PMU_COUNTER, FI_RESET_CNT_VALUE);
            /*
            cpu_sync_barrier(&cpu_glb_sync);
            fault_inj();
            FI_COUNTER_RESET;
            cpu_sync_barrier(&cpu_glb_sync);
            */
            /*************************************************/
            static size_t fi_cpu_attendance[PLAT_CPU_NUM] = {0};
            unsigned long fi_cpu = redundancy_report.targeted_cpu[fi_cpu_attendance[cpu()->id]];
            if((cpu()->id == fi_cpu) && (redundancy_report.fault_is_active == false)){
                unsigned long seed = sysreg_cntp_tval_el2_read();
                unsigned long bitflip = RAND(seed, (sizeof(unsigned long)*8)-1);
                unsigned long fault_offset = 0; 

                switch(redundancy_report.fault_location[redundancy_report.total_faults])
                {
                    case CPU_FAULT_INJ:
                        /*********  CPU Error Injection **********/        
                        fault_offset = RAND(seed, ((sizeof(cpu()->vcpu->regs.x)/sizeof(long))-1));
                        // Bao uses the SP of the guest to save/restore the guest's vcpu
                        // while(fault_offset /*==*/ >= SP_OFFSET_REG){ 
                        //     seed = sysreg_cntp_tval_el2_read();
                        //     fault_offset = RAND(seed, ((sizeof(cpu()->vcpu->regs.x)/sizeof(long))-1));
                        // }

                        switch(fault_offset){
                            case (sizeof(cpu()->vcpu->regs.x)/sizeof(long)):      // Fault on PC (R15)
                                cpu()->vcpu->regs.elr_hyp ^= (1<<bitflip);
                                break;

                            case ((sizeof(cpu()->vcpu->regs.x)/sizeof(long))-1):  // Fault on LR (R14)
                                unsigned int lr_svc;
                                __asm__ volatile ("mrs %0, LR_svc \n":"=r" (lr_svc));
                                lr_svc ^= (1<<bitflip);
                                __asm__ volatile ("msr LR_svc, %0 \n":: "r" (lr_svc));
                                break;

                            default:
                                cpu()->vcpu->regs.x[fault_offset] ^= (1<<bitflip);
                                // cpu()->vcpu->regs.x[fault_offset] = cpu()->vcpu->regs.x[fault_offset];  // Uncomment to simulate the fault injection
                                break;
                        }
                       
                        redundancy_report.faulted_reg[redundancy_report.total_faults] = fault_offset;
                        redundancy_report.bit_flipped[redundancy_report.total_faults] = bitflip;
                        break;

                    case MEMORY_FAULT_INJ:
                       /*********  Memory Error Injection **********/
                        paddr_t *address = (paddr_t *)cpu()->vcpu->vm->config->platform.safe_mem_addr;
                        size_t mem_size = cpu()->vcpu->vm->config->platform.safe_mem_size;
                        fault_offset = RAND(seed, (mem_size-1));
                        *(address+fault_offset) ^= (1<<bitflip);
                        // *(address+fault_offset) = *(address+fault_offset);       // Uncomment to simulate the fault injection
                        break;
                }
                redundancy_report.injected_faults[cpu()->id]++;
                redundancy_report.total_faults++;
                redundancy_report.fault_is_active = true;
            }
            /*
            if(redundancy_report.total_faults >= MAX_INJECTIONS){
            if(cpu_attendance[cpu()->id]++ <= 5){//MAX_INJECTIONS){
                if(FI_TRIGGER == PMU_TRIGGER){
                    FI_COUNTER_RESET;
                } 
                else {
                    fi_set_next_timer_event();
                }  
            } else {
                if(FI_TRIGGER == PMU_TRIGGER) FI_COUNTER_STOP;
            }
            */
            if(fi_cpu_attendance[cpu()->id] >= MAX_INJECTIONS){
                FI_COUNTER_STOP;
            }
            fi_cpu_attendance[cpu()->id]++;
            /*************************************************/
            break;
        case (1<<HYP_CYCLES_PMU_COUNTER):
            redundancy_report.counter_ovf[cpu()->id][HYP_CYCLES_PMU_COUNTER]++;
            PMU_CLEAR_OVFW_BIT(HYP_CYCLES_PMU_COUNTER);
            PMU_COUNTER_WRITE(HYP_CYCLES_PMU_COUNTER, 0);
            break;
        case (1<<GUEST_CYCLES_PMU_COUNTER):
            redundancy_report.counter_ovf[cpu()->id][GUEST_CYCLES_PMU_COUNTER]++;
            PMU_CLEAR_OVFW_BIT(GUEST_CYCLES_PMU_COUNTER);
            PMU_COUNTER_WRITE(GUEST_CYCLES_PMU_COUNTER, 0);
            break;
        default:
            break;
    }
}

static void cpu_cycle_sched()
{
    PMU_ENABLE;
    PMU_CYCLE_COUNTER_ENABLE(SCHED_PMU_COUNTER, PMU_SCHED_EVENT);
    PMU_ENABLE_INTERRUPT(SCHED_PMU_COUNTER);
    PMU_COUNTER_WRITE(SCHED_PMU_COUNTER, SCHED_RESET_CNT_VALUE);
    // SCHED_COUNTER_START;

    /*** Benchmarks ***/
    PMU_CYCLE_COUNTER_ENABLE(HYP_CYCLES_PMU_COUNTER, PMU_HYP_EVENT);
    PMU_ENABLE_INTERRUPT(HYP_CYCLES_PMU_COUNTER);
    PMU_COUNTER_WRITE(HYP_CYCLES_PMU_COUNTER, 0);
    // HYP_CYCLES_COUNTER_START;

    PMU_CYCLE_COUNTER_ENABLE(GUEST_CYCLES_PMU_COUNTER, PMU_HYP_EVENT);
    PMU_ENABLE_INTERRUPT(GUEST_CYCLES_PMU_COUNTER);
    PMU_COUNTER_WRITE(GUEST_CYCLES_PMU_COUNTER, 0);
    /******************/
    
    interrupts_reserve(PMU_INT_ID, pmu_irq);
    interrupts_cpu_enable(PMU_INT_ID, true);
}

void sched_start() {
    sched_next();
    if(config.redundancy == true){
        cpu_cycle_sched();
    }
    
    if (list_size(&cpu()->vcpu_list) > 1) {
        sched_set_next_timer_event();
    }
}

long sched_hypercall(void)
{
    long res = HC_E_SUCCESS;

    sched_next();

    /**
     * If there is a new vcpu we need to check if its PSCI state is on. If not,
     * let's enter idle and wait for someaone to wake us up.
     * TODO: rewrite this check with an arch agnostic api
     */
    if (cpu()->vcpu->arch.psci_ctx.state == OFF) {
        cpu_idle();
    }

    return res;
}
