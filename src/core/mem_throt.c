/**
 * SPDX-License-Identifier: Apache-2.0 
 * Copyright (c) Bao Project and Contributors. All rights reserved
 */

#include <mem_throt.h>
#include <cpu.h>

/**
 * @brief Callback function called when the memory throttling period timer interrupts.
 *
 * @param int_id The IRQ ID associated with the timer interrupt.
 */
void mem_throt_period_timer_callback(irqid_t int_id) {
    if(int_id == 50) return;
    // Disable the timer.
    timer_disable();

    // Disable the event counter for memory throttling.
    events_cntr_disable(cpu()->mem_throt.counter_id);

    // Print a message indicating the memory throttling timer has been triggered.
    // printk("mem_throt_timer\n");

    // Reschedule the timer interrupt for the next memory throttling period.
    timer_reschedule_interrupt(cpu()->mem_throt.period_counts);

    // Configure event counter for memory throttling.
    events_cntr_set(cpu()->mem_throt.counter_id, cpu()->mem_throt.budget);

    // If memory was previously throttled, enable IRQ for the event counter and 
	// reset the throttle flag.
    if (cpu()->mem_throt.throttled) {
        events_cntr_irq_enable((irqid_t)cpu()->mem_throt.counter_id);
        cpu()->mem_throt.throttled = false;
    }

    // Enable the event counter for memory throttling.
    events_cntr_enable(cpu()->mem_throt.counter_id);
    // pmu_enable();

    // Enable the timer again.
    timer_enable();
}

/**
 * @brief Callback function called when a memory throttling event counter 
 *        overflows.
 *
 * @param int_id The IRQ ID associated with the overflow event.
 */
void mem_throt_event_overflow_callback(irqid_t int_id) {
	if(int_id == platform.arch.events.events_irq_offset)
	{
	    // Clear the counter overflows
        events_clear_cntr_ovs(cpu()->mem_throt.counter_id);

        // Disable the events counter
        events_cntr_disable(cpu()->mem_throt.counter_id);

        // Disable the IRQ for the event counter
        events_cntr_irq_disable(cpu()->mem_throt.counter_id);

        // Set the memory throttling state to throttled (true).
        cpu()->mem_throt.throttled = true;

        sysreg_icc_dir_el1_write(23);
        sysreg_icc_eoir1_el1_write(23);
        events_cntr_set(cpu()->mem_throt.counter_id, cpu()->mem_throt.budget);
        
        // Throttle the core by idling the CPU.
        cpu_standby();
    }
}

/**
 * @brief Initializes the memory throttling timer with the provided IRQ handler.
 *
 * @param handler The IRQ handler to be set for the timer.
 */
void mem_throt_timer_init(irq_handler_t handler) {
    // Define the IRQ callback with the provided handler.
    timer_define_irq_callback(handler);

    // Initialize the memory throttling timer with the given period in microseconds.
    cpu()->mem_throt.period_counts = timer_init(cpu()->mem_throt.period_us);
}


/**
 * @brief Initializes memory throttling events (performance monitor and timer).
 *
 * @param event The event type for memory throttling.
 * @param budget The memory budget for the memory throttling.
 * @param handler The IRQ handler to be set for the event counter.
 */
void mem_throt_events_init(events_enum event, unsigned long budget, irq_handler_t handler) {
    // Allocate an event counter for memory throttling.
    if ((cpu()->mem_throt.counter_id = events_cntr_alloc()) == ERROR_NO_MORE_EVENT_COUNTERS) {
        ERROR("No more event counters!");
    }

    // Set the event type for the memory throttling event counter.
    events_set_evtyper(cpu()->mem_throt.counter_id, event);

    // Set the budget for memory throttling.
    events_cntr_set(cpu()->mem_throt.counter_id, budget);

    // Set the IRQ callback handler for the memory throttling event counter.
    events_cntr_set_irq_callback(handler, cpu()->mem_throt.counter_id);

    // Clear any counter overflows for the memory throttling event counter.
    events_clear_cntr_ovs(cpu()->mem_throt.counter_id);

    // Enable interrupts for the current CPU.
    events_interrupt_enable();//cpu()->id);

    // Enable IRQ for the memory throttling event counter.
    events_cntr_irq_enable(cpu()->mem_throt.counter_id);

    // Enable event handling.
    events_enable();

    // Enable the memory throttling event counter.
    events_cntr_enable(cpu()->mem_throt.counter_id);
}

/**
 * @brief Initializes memory throttling mechanism.
 *
 * @param budget The memory budget in bytes.
 * @param period_us The period in microseconds for memory throttling.
 */
void mem_throt_init(unsigned long budget, uint64_t period_us) {

    cpu()->mem_throt.throttled = false;
    cpu()->mem_throt.budget = budget;
    cpu()->mem_throt.period_us = period_us;

    mem_throt_timer_init(mem_throt_period_timer_callback);
    mem_throt_events_init(bus_cycles, cpu()->mem_throt.budget, mem_throt_event_overflow_callback);
}

void mem_wakeup(void){
    events_cntr_enable(cpu()->mem_throt.counter_id);
        // Disable the IRQ for the event counter
    events_cntr_irq_enable(cpu()->mem_throt.counter_id);
}
