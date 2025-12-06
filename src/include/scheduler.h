#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "process.h"

// Time slice in timer ticks (100Hz timer, so 10 = 100ms)
#define DEFAULT_TIME_SLICE 10

// Scheduler functions
void scheduler_init(void);
void scheduler_start(void);
void schedule(void);

// Called from timer interrupt
void scheduler_tick(void);

// Add/remove processes from ready queue
void scheduler_add_process(pcb_t *process);
void scheduler_remove_process(pcb_t *process);

// Context switch (implemented in assembly)
extern void context_switch(uint32_t *old_esp, uint32_t new_esp);

// Get scheduler statistics
uint32_t scheduler_get_ticks(void);
uint32_t scheduler_get_switches(void);

#endif // SCHEDULER_H
