#ifndef FAULT_INJ_H
#define FAULT_INJ_H

#include <redundancy.h>
#include <vmm.h>
#include <cpu.h>
#include <config.h>

// Microsoft parameters for the linear congruential generator (LCG)
#define RAND(seed, max) ((214013 * seed + 2531011) % (-1)) % (max + 1);

#define FI_PMU_COUNTER 0

#define FI_TRIGGER  PMU_TRIGGER

#define TIMER_TRIGGER    0
#define PMU_TRIGGER      1

#define FI_RESET_CNT_VALUE  0xFFFFC000
                         // 0xFFFFF000

#define FI_PMU_EVENT        ST_RETIRED
#define ST_RETIRED          0x07        // Usado no scheduler
#define CPU_CYCLE_EVENT     0x11

/***************** Failed PMU Events ******************
#define LD_RETIRED              0x06    // Nope        // there are more loads than stores
#define INST_RETIRED            0x08    // Nope
#define PC_WRITE_RETIRED        0x0C    // Nope
#define BR_IMMED_RETIRED        0x0D    // Nope
#define UNALIGNED_LDST_RETIRED  0x0F    // Nope
#define BR_MIS_PRED             0x10    // Nope
#define CPU_CYCLE_EVENT         0x11    // Nope
#define BR_PRED                 0x12    // Nope
#define INST_SPEC               0x1B    // Nope
#define BR_RETIRED              0x21    // Nope
#define KITE_COND_BR_RETIRED    0xD5    // Nope   // Conditional branch executed
#define KITE_VSCTLR_CHANGED     0xD9    // Nope   // Instruction architecturally executed, MCR to VSCTLR
******************************************************/

#define FI_COUNTER_ENABLE   FI_PMU_CYCLE_COUNTER_ENABLE(FI_PMU_COUNTER);
#define FI_COUNTER_START    PMU_COUNTER_START(FI_PMU_COUNTER);
#define FI_COUNTER_STOP     PMU_COUNTER_STOP(FI_PMU_COUNTER);
#define FI_COUNTER_RESET    PMU_COUNTER_WRITE(FI_PMU_COUNTER, FI_RESET_CNT_VALUE);
#define FI_ENABLE_INTERRUPT PMU_ENABLE_INTERRUPT(FI_PMU_COUNTER);
#define SET_FI_FREQ(freq)   PMU_COUNTER_WRITE(FI_PMU_COUNTER, FI_RESET_CNT_VALUE);
// #define FI_COUNTER_RESET_AND_START  sysreg_pmcr_el2_write(PMU_COUNTER_RESET_AND_START);

#define FI_PMU_CYCLE_COUNTER_ENABLE(cnt)                                          \
            sysreg_pmselr_el2_write(cnt);                                      \
            (sysreg_pmxevtyper_el2_write((1<<NSH_BIT_OFF)|FI_PMU_EVENT));

#define MAX_INJECTIONS  20
#define MAX_INJECTIONS_VECTOR (MAX_INJECTIONS+1)
#define CPU_FAULT_INJ 0
#define MEMORY_FAULT_INJ 1

struct fault_report{
    /* Fault Injection Info */
    unsigned long targeted_cpu[MAX_INJECTIONS_VECTOR];   // Cointains information about the core # to inject the fault 
    unsigned long fault_location[MAX_INJECTIONS_VECTOR]; // fault_location: 0 -> CPU     1 -> Memory 
    unsigned long faulted_reg[MAX_INJECTIONS_VECTOR];    // Register in which the fault was injected 
    unsigned long bit_flipped[MAX_INJECTIONS_VECTOR];    // Offset of the flipped bit
    spinlock_t fault_queue;
    bool fault_is_active;

    /* Fault Injection Summary */
    unsigned long total_faults;
    unsigned long injected_faults[PLAT_CPU_NUM];    // Counts the faults injected in each core
    
    /* Redundancy Mechanism trigger Info */
    unsigned long rollback_triggered[PLAT_CPU_NUM];      // Number of times each core has a rollback
    unsigned long rollforward_triggered[PLAT_CPU_NUM];   // Number of times each core performs a rollforward
    unsigned long system_resets;
    unsigned long cpu_attendance[PLAT_CPU_NUM];          // Number of times each core enters the pmu irq handler

    /* Fault Detected Location */
    unsigned long cpu_faults[PLAT_CPU_NUM];
    unsigned long mem_faults[PLAT_CPU_NUM];
    unsigned long cpu_mem_fault[PLAT_CPU_NUM];

    /**/
    unsigned long counter_ovf[PLAT_CPU_NUM][4];
};

void fault_inj();
void fault_injection_init();
void fault_inj_report_print(unsigned long cpu, struct vcpu* vcpu);
void fi_set_next_timer_event(void);

#endif /* FAULT_INJ_H */
