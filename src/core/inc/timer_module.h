/**
 * SPDX-License-Identifier: Apache-2.0 
 * Copyright (c) Bao Project and Contributors. All rights reserved
 */

#ifndef __TIMER_MOD_H__
#define __TIMER_MOD_H__s

#include <interrupts.h>
#include <arch/timer_module.h>

/**
 * @brief Initializes the timer with the specified period.
 *
 * @param period The timer period in microseconds.
 * @return The result of the timer architecture-specific initialization.
 */
static inline uint64_t timer_init(uint64_t period) {
    return timer_arch_init(period);
}

/**
 * @brief Enables the timer.
 */
static inline void timer_enable(void) {
    timer_arch_enable();
}

/**
 * @brief Disables the timer.
 */
static inline void timer_disable(void) {
    timer_arch_disable();
}

/**
 * @brief Defines the IRQ callback function for the timer.
 *
 * @param handler The IRQ handler function to set for the timer.
 */
static inline void timer_define_irq_callback(irq_handler_t handler) {
    timer_arch_define_irq_callback(handler);
}

/**
 * @brief Reschedules the timer interrupt with the given count value.
 *
 * @param count The count value to reschedule the timer interrupt.
 */
static inline void timer_reschedule_interrupt(uint64_t count) {
    timer_arch_reschedule_interrupt(count);
}

/**
 * @brief Reschedules the timer interrupt with the given period value in 
 *        microseconds.
 *
 * @param period Period value in microseconds to reschedule the timer interrupt.
 * @return The result of the timer architecture-specific rescheduling.
 */
static inline uint64_t timer_reschedule_interrupt_us(uint64_t period) {
    return timer_arch_reschedule_interrupt_us(period);
}

#endif /* __TIMER_MOD_H__ */