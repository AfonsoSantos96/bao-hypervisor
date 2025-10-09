/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) Bao Project and Contributors. All rights reserved.
 */

#include <fault_inj.h>

// Microsoft parameters for the linear congruential generator (LCG)
// #define RAND(seed, max) ((214013 * seed + 2531011) % (-1)) % (max + 1);


static inline timer_value_t fi_next_event_time(void) 
{
    // hardcoded 60 ms time slice
    return timer_arch_get_count();// + TIME_MS(3);
}

/*unsigned int srand(unsigned int seed, unsigned int max) {
    // Parameters for the LCG (these are commonly used values)l
    unsigned int a = 214013; //1664525;
    unsigned int c = 2531011; //1013904223;
    long m = -1;
    // BSD:         a = 1103515245  c = 12345
    // Microsoft:   a = 214013      c = 2531011
 
    // Following the linear congruential generator (LCG)
    seed = (a * seed + c) % m;

    return seed % (max + 1);    // Return a number between 0 and max
}*/

struct fault_report redundancy_report;

spinlock_t vcpu_ended_lock = SPINLOCK_INITVAL;
// unsigned long cpu_hash[PLAT_CPU_NUM];
unsigned long mem_hash[PLAT_CPU_NUM];

void fi_set_next_timer_event(void)
{
    struct timer_event *timer_event = &cpu()->sched.timer_event;
    timer_value_t timer = fi_next_event_time();
    timer_event_set(timer_event, timer, fault_inj);
    timer_event_add(timer_event);
}


// void fault_inj()
// {
//         /* Inject Error */
//     unsigned long fi_cpu = redundancy_report.targeted_cpu[redundancy_report.total_faults];
//     cpu_sync_barrier(&cpu_glb_sync);
//     spin_lock(&redundancy_report.fault_queue);
//     if(cpu()->id == fi_cpu && redundancy_report.fault_is_active == false){
//        unsigned long seed = sysreg_cntp_tval_el2_read();
//        unsigned long bitflip = RAND(seed, sizeof(unsigned long)*8);
//        unsigned long fault_offset = 0; 

//        switch(redundancy_report.fault_location[redundancy_report.total_faults])
//        {
//            case CPU_FAULT_INJ:
//                /*********  CPU Error Injection **********/        
//                fault_offset = RAND(seed, ((sizeof(cpu()->vcpu->regs.x)/sizeof(long))-1));
//                // Bao uses the SP of the guest to save/restore the guest's vcpu
//                while(fault_offset == SP_OFFSET_REG){ 
//                    seed = sysreg_cntp_tval_el2_read();
//                    fault_offset = RAND(seed, ((sizeof(cpu()->vcpu->regs.x)/sizeof(long))-1));
//                }

//                cpu()->vcpu->regs.x[fault_offset] ^= (1<<bitflip);
//                redundancy_report.faulted_reg[redundancy_report.total_faults] = fault_offset;
//                redundancy_report.bit_flipped[redundancy_report.total_faults] = bitflip;
//                break;

//            case MEMORY_FAULT_INJ:
//                /*********  Memory Error Injection **********/
//                paddr_t *address = (paddr_t *)cpu()->vcpu->vm->config->platform.safe_mem_addr;
//                size_t mem_size = cpu()->vcpu->vm->config->platform.safe_mem_size;
//                fault_offset = RAND(seed, (mem_size-1));
//                *(address+fault_offset) ^= (1<<bitflip);
//                break;
//        }
//         redundancy_report.injected_faults[cpu()->id]++;
//         redundancy_report.total_faults++;
//         redundancy_report.fault_is_active = true;
//     }
    
//     spin_unlock(&redundancy_report.fault_queue);
//     cpu_sync_barrier(&cpu_glb_sync);
//     // if(redundancy_report.total_faults >= MAX_INJECTIONS){
//     if(redundancy_report.total_faults <= 15){//MAX_INJECTIONS){
//         if(FI_TRIGGER == PMU_TRIGGER){
//             FI_COUNTER_RESET;
//         } else {
//             fi_set_next_timer_event();
//         }  
//     } else {
//         if(FI_TRIGGER == PMU_TRIGGER) FI_COUNTER_STOP;
//     }
// }

void fault_inj()
{
        /* Inject Error */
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
                while(fault_offset == SP_OFFSET_REG){ 
                    seed = sysreg_cntp_tval_el2_read();
                    fault_offset = RAND(seed, ((sizeof(cpu()->vcpu->regs.x)/sizeof(long))-1));
                }

                cpu()->vcpu->regs.x[fault_offset] ^= (1<<bitflip);
                // cpu()->vcpu->regs.x[fault_offset] = cpu()->vcpu->regs.x[fault_offset];  // Uncomment to simulate the fault injection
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

    // if(redundancy_report.total_faults >= MAX_INJECTIONS){
    if(fi_cpu_attendance[cpu()->id]++ <= MAX_INJECTIONS){
        fi_set_next_timer_event(); 
    }
    fi_cpu_attendance[cpu()->id]++;
}

void fault_injection_init()
{
    redundancy_report.total_faults = 0;
    redundancy_report.fault_queue = SPINLOCK_INITVAL;
    // Only starts injecting errors after the 1st checkpoint
    redundancy_report.fault_is_active = false;//true;

    if (cpu_is_master()) {
        // Get target cores list ready with default FI
        for(size_t i = 0; i < MAX_INJECTIONS; i++) {
            redundancy_report.targeted_cpu[i] = i % PLAT_CPU_NUM;
            // Alternate fault types for each core
           if ((i / PLAT_CPU_NUM) % 2 == 0) {
                redundancy_report.fault_location[i] = CPU_FAULT_INJ; // Even round: CPU fault
           } else {
               redundancy_report.fault_location[i] = MEMORY_FAULT_INJ; // Odd round: Memory fault
           }
        }
    }
    cpu_sync_barrier(&cpu_glb_sync);

    // Timer trigger
    if(FI_TRIGGER == TIMER_TRIGGER){
        fi_set_next_timer_event();
    } else {
        // PMU trigger
        PMU_CYCLE_COUNTER_ENABLE(FI_PMU_COUNTER, PMU_SCHED_EVENT);
        PMU_ENABLE_INTERRUPT(FI_PMU_COUNTER);
        PMU_COUNTER_WRITE(FI_PMU_COUNTER, FI_RESET_CNT_VALUE);
        FI_COUNTER_START;
    }
}

static unsigned long mem_hashing(struct vcpu* vcpu, size_t count)
{
    unsigned long addr_off = 0;
    for(size_t i = 0; i < config.vmlist_size; i++){
        addr_off |= config.vmlist[i].entry;
    }
    addr_off = ~addr_off;
    
    unsigned long base_mem = vcpu->vm->config->platform.regions[0].base;
    unsigned long size_mem = vcpu->vm->config->platform.regions[0].size;
    unsigned long regs = 0;

    unsigned long *data = (unsigned long*) vcpu->vm->config->platform.safe_mem_addr;
     /******************************** CRC32 ********************************/
    uint32_t crc = 0xFFFFFFFF;
    unsigned long check_value = 0;

    for (size_t i = 0; i < count; i++) {
        check_value = (unsigned long)*data;
        if(in_range(check_value, base_mem, size_mem)){
            check_value = (check_value & addr_off);
        }

        crc ^= check_value;//*data;
        for (int j = 0; j < 8; j++) {
            if (crc & 1)
                crc = (crc >> 1) ^ 0xEDB88320;  // Standard polynomial      Other options: 0x1EDC6F41; 0x04C11DB7;
            else
                crc >>= 1;
        }
        data++;
    }
    regs = ~crc;

    return regs;
}

void fault_inj_report_print(unsigned long cpu, struct vcpu* vcpu)
{
    static unsigned long vcpu_ended = 0;
    static unsigned long hyp_cpu_cycles[PLAT_CPU_NUM] = {0};
    static unsigned long guest_cpu_cycles[PLAT_CPU_NUM] = {0};
    
    sysreg_pmselr_el2_write(HYP_CYCLES_PMU_COUNTER);
    hyp_cpu_cycles[cpu] = sysreg_pmxevcntr_el2_read();

    sysreg_pmselr_el2_write(GUEST_CYCLES_PMU_COUNTER);
    guest_cpu_cycles[cpu] = sysreg_pmxevcntr_el2_read();

    spin_lock(&vcpu_ended_lock);
    vcpu_ended |= (1<<cpu);
    spin_unlock(&vcpu_ended_lock);

    mem_hash[cpu] = mem_hashing(vcpu, vcpu->vm->config->platform.safe_mem_size/sizeof(unsigned long));

    if(cpu_is_master()) {

        while (vcpu_ended != 7);
        
        console_printk("\n\n=================================================\n");
        console_printk(" CPU | Injected Faults   | Redundancy Mechanism |\n");
        console_printk("=================================================\n");

        for (int cpu = 0; cpu < PLAT_CPU_NUM; cpu++) {
            console_printk("     | CPU_Faults: %d     | Rollback: %d\n", 
                           redundancy_report.cpu_faults[cpu],//CPU_Faults[cpu], 
                           redundancy_report.rollback_triggered[cpu]);
            console_printk(" %d   | Mem_Faults: %d     | Rollforward: %d\n", 
                           cpu,
                           redundancy_report.mem_faults[cpu],//MEM_Faults[cpu], 
                           redundancy_report.rollforward_triggered[cpu]);
            console_printk("     | Total_Faults: %d  | Checkpoints: %d\n", 
                           redundancy_report.cpu_mem_fault[cpu],//Total_Faults[cpu], 
                           redundancy_report.cpu_attendance[cpu]);
            console_printk("=================================================\n");
        }

        console_printk("\n\tTotal System Faults Injected: %d\n", redundancy_report.total_faults);
        console_printk("\tSystem Resets: %d\n", redundancy_report.system_resets);
        console_printk("\t\tMemory hash: \n\t%d\t%d\t%d", mem_hash[0], mem_hash[1], mem_hash[2]);

        unsigned long long hyp_average_cycles = 0;
        unsigned long long guest_average_cycles = 0;
        for(size_t i=0; i<PLAT_CPU_NUM;i++){
            hyp_average_cycles = hyp_average_cycles + hyp_cpu_cycles[i];
            guest_average_cycles = guest_average_cycles + guest_cpu_cycles[i];
        }
        hyp_average_cycles = (hyp_average_cycles/PLAT_CPU_NUM);
        guest_average_cycles = (guest_average_cycles/PLAT_CPU_NUM);
        console_printk("\n\n\tRedundancy Freq: 0x%x\n", (unsigned long)SCHED_RESET_CNT_VALUE);
        console_printk("\n\tAverage cycles: \nHypervisor: %x\n", (unsigned long)hyp_average_cycles);
        console_printk("Guest: %x\n", (unsigned long)guest_average_cycles);
        console_printk("\n=================================================\n");
    }
}
