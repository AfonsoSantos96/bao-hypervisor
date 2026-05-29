/**
 * SPDX-License-Identifier: Apache-2.0 
 * Copyright (c) Bao Project and Contributors. All rights reserved
 */

#ifndef __mem_throt_H__
#define __mem_throt_H__

#include <timer_module.h>
#include <events.h>
#include <bitmap.h>

typedef struct mem_throt_info {
	unsigned long budget;              
	bool throttled;			 
	unsigned long counter_id;
	unsigned long long period_us;
	unsigned long long period_counts;
}mem_throt_t;


void mem_throt_init(unsigned long budget, unsigned long long period_us);
void mem_throt_period_timer_callback(irqid_t int_id);
void mem_wakeup(void);

/* budget is used up. PMU generate an interrupt */
void mem_throt_event_overflow_callback(irqid_t); 
void mem_throt_process_overflow(void);

void mem_throt_timer_init(irq_handler_t hander);
void mem_throt_events_init(events_enum event, unsigned long budget, irq_handler_t handler);

#endif /* __mem_throt_H__ */