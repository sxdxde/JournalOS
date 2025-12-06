#ifndef PROCESS_H
#define PROCESS_H

#include <stdint.h>

// Maximum number of processes
#define MAX_PROCESSES 8

// Process stack size (4KB per process)
#define PROCESS_STACK_SIZE 4096

// Process states
typedef enum {
  PROCESS_UNUSED = 0, // Slot is available
  PROCESS_READY,      // Ready to run
  PROCESS_RUNNING,    // Currently executing
  PROCESS_BLOCKED,    // Waiting for I/O or event
  PROCESS_TERMINATED  // Finished execution
} process_state_t;

// CPU context saved during context switch
typedef struct {
  uint32_t edi;
  uint32_t esi;
  uint32_t ebp;
  uint32_t esp_dummy; // Ignored by popad
  uint32_t ebx;
  uint32_t edx;
  uint32_t ecx;
  uint32_t eax;
  uint32_t eip;
  uint32_t cs;
  uint32_t eflags;
} __attribute__((packed)) cpu_context_t;

// Process Control Block (PCB)
typedef struct {
  uint32_t pid;          // Process ID
  process_state_t state; // Current state
  uint32_t esp;          // Stack pointer
  uint32_t stack_base;   // Base of stack allocation
  char name[32];         // Process name
  uint32_t time_slice;   // Remaining time slice (ticks)
  uint32_t total_ticks;  // Total CPU time used
} pcb_t;

// Process management functions
void process_init(void);
int process_create(const char *name, void (*entry_point)(void));
void process_terminate(uint32_t pid);
void process_yield(void);
pcb_t *process_get_current(void);
pcb_t *process_get_by_pid(uint32_t pid);

// Get process statistics
int process_get_count(void);
void process_list(void);

#endif // PROCESS_H
