#include <arch/pmu.h>
#include <cpu.h>
#include <bitmap.h>

unsigned long pmu_cntr_alloc(void)
{
    uint32_t index = PMU_N_CNTR_GIVEN;

    for (bitmap_t __bit = bitmap_get(cpu()->events_bitmap, index); index < cpu()->implemented_event_counters;
                        __bit = bitmap_get(cpu()->events_bitmap, ++index))
        if(!__bit)
            break;

    if(index == cpu()->implemented_event_counters)
        return ERROR_NO_MORE_EVENT_COUNTERS;

    bitmap_set(cpu()->events_bitmap, index);
    return index;
}

void pmu_cntr_free(size_t counter)
{
    bitmap_clear(cpu()->events_bitmap, counter);
}

void pmu_interrupt_handler(irqid_t int_id)
{
    unsigned long pmovsclr = sysreg_pmovsclr_el0_read();

    for (size_t index = PMU_N_CNTR_GIVEN; index < (cpu()->implemented_event_counters - 1); index++)
    {
        if(bit_get(pmovsclr, index))
        {
            cpu()->array_interrupt_functions[index](int_id);
        }
    }
}

/* Enable the pmu in the EL2*/
void pmu_enable(void)
{
    unsigned long pmcr = sysreg_pmcr_el0_read();
    unsigned long mdcr = sysreg_mdcr_el2_read();

    cpu()->implemented_event_counters = ((pmcr & PMCR_EL0_N_MASK) >> PMCR_EL0_N_POS);

    // mdcr &= ~MDCR_EL2_HPMN_MASK;
	mdcr |= MDCR_EL2_HPME + (PMU_N_CNTR_GIVEN);

    sysreg_mdcr_el2_write(mdcr);

    // Enable PMU
    sysreg_pmcr_el0_write(pmcr|PMCR_EL0_ENABLE);
}

void pmu_interrupt_enable(void)//unsigned long cpu_id)
{
    if(!interrupts_reserve((platform.arch.events.events_irq_offset /*+ cpu_id*/), 
                            pmu_interrupt_handler)) {
        ERROR("Failed to assign PMU interrupt id = %d\n", 
            platform.arch.events.events_irq_offset /*+ cpu_id*/);
    }
    interrupts_arch_enable((platform.arch.events.events_irq_offset /*+ cpu_id*/), true);
}

void pmu_define_event_cntr_irq_callback(irq_handler_t handler, size_t counter)
{
    cpu()->array_interrupt_functions[counter] = handler;
}