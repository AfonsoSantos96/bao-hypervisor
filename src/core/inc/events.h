#ifndef __EVENTS_H__
#define __EVENTS_H__

#include <arch/events.h>

#define EVENTS_CNTR_MAX_NUM    EVENTS_ARCH_CNTR_MAX_NUM


typedef enum {
    mem_access = 0,
    l2_cache_access,
    bus_access,
    bus_cycles,
    external_mem_request,
    l2_cache_refill
}events_enum;

static inline size_t events_cntr_alloc(void)
{
    return events_arch_cntr_alloc();
}

static inline void events_cntr_free(size_t counter)
{
    events_arch_cntr_free(counter);
}

/* enable events */
static inline void events_enable(void)
{
    events_arch_enable();
}

/* disable events */
static inline void events_disable(void)
{
    events_arch_disable();
}

/* enable events counter */
static inline int events_cntr_enable(size_t counter)
{
    return events_arch_cntr_enable(counter);
}

/* disable events counter */
static inline void events_cntr_disable(size_t counter)
{
    events_arch_cntr_disable(counter);
}

/* set event counter value */
static inline void events_cntr_set(size_t counter, unsigned long value)
{
    events_arch_cntr_set(counter, value);
}

/* get event counter value */
static inline uint64_t events_get_cntr_value(size_t counter)
{
    return events_arch_get_cntr_value(counter);
}

/* define event to count */
static inline void events_set_evtyper(size_t counter, events_enum event)
{
    events_arch_set_evtyper(counter, event);
}

/*enable events interrupt*/
static inline void events_interrupt_enable(void)//unsigned long cpu_id)
{
    events_arch_interrupt_enable();//cpu_id);
}

/*disable events interrupt*/
static inline void events_interrupt_disable(void)//unsigned long cpu_id)
{
    events_arch_interrupt_disable();//cpu_id);
}

/* enable event counter interrupt */
static inline void events_cntr_irq_enable(size_t counter)
{
    events_arch_cntr_irq_enable(counter);
}

/* disable event counter interrupt */
static inline void events_cntr_irq_disable(size_t counter)
{
    events_arch_cntr_irq_disable(counter);
}

/* Clear counter overflow status */
static inline void events_clear_cntr_ovs(size_t counter)
{
    events_arch_clear_cntr_ovs(counter);
}

/* set event counter interrupt callback */
static inline void events_cntr_set_irq_callback(irq_handler_t handler, size_t counter)
{
    events_arch_cntr_set_irq_callback(handler, counter);
}

#endif /* __EVENTS_H__ */