/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) Bao Project and Contributors. All rights reserved.
 */

#ifndef SCHED_H
#define SCHED_H

#include <bao.h>

#define SCHED_PMU_COUNTER 2
#define SCHED_COUNTER_START    PMU_COUNTER_START(SCHED_PMU_COUNTER);
#define SCHED_COUNTER_STOP     PMU_COUNTER_STOP(SCHED_PMU_COUNTER);

/*** Benchmarks ***/
#define HYP_CYCLES_PMU_COUNTER 3
#define HYP_CYCLES_COUNTER_START    PMU_COUNTER_START(HYP_CYCLES_PMU_COUNTER);
#define HYP_CYCLES_COUNTER_STOP     PMU_COUNTER_STOP(HYP_CYCLES_PMU_COUNTER);

#define GUEST_CYCLES_PMU_COUNTER 1
#define GUEST_CYCLES_COUNTER_START    PMU_COUNTER_START(GUEST_CYCLES_PMU_COUNTER);
#define GUEST_CYCLES_COUNTER_STOP     PMU_COUNTER_STOP(GUEST_CYCLES_PMU_COUNTER);
/******************/

void sched_start(void);
long sched_hypercall(void);

#endif /* SCHED_H */
