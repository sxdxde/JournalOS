#include "../include/scheduler.h"
#include "../include/process.h"

// Ready queue (circular buffer)
#define READY_QUEUE_SIZE MAX_PROCESSES
static pcb_t *ready_queue[READY_QUEUE_SIZE];
static int queue_head = 0;
static int queue_tail = 0;
static int queue_count = 0;

// Scheduler statistics
static uint32_t total_ticks = 0;
static uint32_t context_switches = 0;

// Scheduler state
static int scheduler_running = 0;

// External functions from process.c
extern pcb_t *process_get_table(void);
extern void process_set_current(pcb_t *proc);

// Context switch assembly implementation
// Saves callee-saved registers on old stack, loads new stack
__asm__(".global context_switch\n"
        "context_switch:\n"
        "    mov 4(%esp), %eax\n" // old_esp pointer
        "    mov 8(%esp), %ecx\n" // new_esp value
        "\n"
        "    # Save callee-saved registers on current stack\n"
        "    push %ebp\n"
        "    push %ebx\n"
        "    push %esi\n"
        "    push %edi\n"
        "\n"
        "    # Save current ESP\n"
        "    mov %esp, (%eax)\n"
        "\n"
        "    # Load new stack\n"
        "    mov %ecx, %esp\n"
        "\n"
        "    # Restore callee-saved registers from new stack\n"
        "    pop %edi\n"
        "    pop %esi\n"
        "    pop %ebx\n"
        "    pop %ebp\n"
        "\n"
        "    ret\n");

void scheduler_init(void) {
  // Clear ready queue
  for (int i = 0; i < READY_QUEUE_SIZE; i++) {
    ready_queue[i] = 0;
  }
  queue_head = 0;
  queue_tail = 0;
  queue_count = 0;

  total_ticks = 0;
  context_switches = 0;
  scheduler_running = 0;
}

// Add process to end of ready queue
void scheduler_add_process(pcb_t *process) {
  if (queue_count >= READY_QUEUE_SIZE) {
    return; // Queue full
  }

  ready_queue[queue_tail] = process;
  queue_tail = (queue_tail + 1) % READY_QUEUE_SIZE;
  queue_count++;
}

// Remove specific process from ready queue
void scheduler_remove_process(pcb_t *process) {
  int found = -1;
  for (int i = 0; i < queue_count; i++) {
    int idx = (queue_head + i) % READY_QUEUE_SIZE;
    if (ready_queue[idx] == process) {
      found = i;
      break;
    }
  }

  if (found >= 0) {
    // Shift remaining elements
    for (int i = found; i < queue_count - 1; i++) {
      int idx = (queue_head + i) % READY_QUEUE_SIZE;
      int next_idx = (queue_head + i + 1) % READY_QUEUE_SIZE;
      ready_queue[idx] = ready_queue[next_idx];
    }
    queue_tail = (queue_tail - 1 + READY_QUEUE_SIZE) % READY_QUEUE_SIZE;
    queue_count--;
  }
}

// Get next process from ready queue (round-robin)
static pcb_t *get_next_process(void) {
  if (queue_count == 0) {
    return 0;
  }

  pcb_t *proc = ready_queue[queue_head];
  queue_head = (queue_head + 1) % READY_QUEUE_SIZE;
  queue_count--;

  return proc;
}

// Main scheduler function - performs round-robin scheduling
void schedule(void) {
  if (!scheduler_running)
    return;

  pcb_t *current = process_get_current();
  pcb_t *next = 0;

  // If current process is running, add back to queue (round-robin)
  if (current && current->state == PROCESS_RUNNING) {
    current->state = PROCESS_READY;
    scheduler_add_process(current);
  }

  // Get next ready process
  next = get_next_process();

  if (!next) {
    // No ready processes - idle or keep current
    if (current && current->state == PROCESS_READY) {
      scheduler_remove_process(current);
      current->state = PROCESS_RUNNING;
    }
    return;
  }

  // Same process - just reset time slice
  if (next == current) {
    next->state = PROCESS_RUNNING;
    next->time_slice = DEFAULT_TIME_SLICE;
    return;
  }

  // Context switch needed
  next->state = PROCESS_RUNNING;
  next->time_slice = DEFAULT_TIME_SLICE;
  context_switches++;

  pcb_t *old = current;
  process_set_current(next);

  if (old && old->state != PROCESS_TERMINATED) {
    // Switch from old to new process
    context_switch(&old->esp, next->esp);
  }
}

// Called from timer interrupt - implements preemption
void scheduler_tick(void) {
  total_ticks++;

  pcb_t *current = process_get_current();
  if (!current)
    return;

  current->total_ticks++;

  if (current->time_slice > 0) {
    current->time_slice--;
  }

  // Time slice expired - preempt and schedule next
  if (current->time_slice == 0) {
    schedule();
  }
}

void scheduler_start(void) { scheduler_running = 1; }

uint32_t scheduler_get_ticks(void) { return total_ticks; }

uint32_t scheduler_get_switches(void) { return context_switches; }
