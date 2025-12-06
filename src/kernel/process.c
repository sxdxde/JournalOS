#include "../include/process.h"
#include "../include/scheduler.h"
#include "../include/vga.h"

// Process table
static pcb_t process_table[MAX_PROCESSES];

// Current running process
static pcb_t *current_process = 0;

// Next available PID
static uint32_t next_pid = 1;

// Process stacks (statically allocated)
static uint8_t process_stacks[MAX_PROCESSES][PROCESS_STACK_SIZE]
    __attribute__((aligned(16)));

void process_init(void) {
  // Clear all process slots
  for (int i = 0; i < MAX_PROCESSES; i++) {
    process_table[i].pid = 0;
    process_table[i].state = PROCESS_UNUSED;
    process_table[i].esp = 0;
    process_table[i].stack_base = 0;
    process_table[i].name[0] = '\0';
    process_table[i].time_slice = 0;
    process_table[i].total_ticks = 0;
  }

  current_process = 0;
  next_pid = 1;
}

// Find a free slot in process table
static int find_free_slot(void) {
  for (int i = 0; i < MAX_PROCESSES; i++) {
    if (process_table[i].state == PROCESS_UNUSED) {
      return i;
    }
  }
  return -1;
}

int process_create(const char *name, void (*entry_point)(void)) {
  // Find free slot
  int slot = find_free_slot();
  if (slot < 0) {
    return -1; // No free slots
  }

  pcb_t *proc = &process_table[slot];

  // Initialize PCB
  proc->pid = next_pid++;
  proc->state = PROCESS_READY;
  proc->time_slice = DEFAULT_TIME_SLICE;
  proc->total_ticks = 0;

  // Copy name
  int i;
  for (i = 0; i < 31 && name[i]; i++) {
    proc->name[i] = name[i];
  }
  proc->name[i] = '\0';

  // Set up stack
  proc->stack_base = (uint32_t)&process_stacks[slot][0];

  // Stack grows downward, so start at top
  uint32_t *stack = (uint32_t *)&process_stacks[slot][PROCESS_STACK_SIZE];

  // Set up initial stack frame for context switch
  // When we context switch TO this process, it will "return" to entry_point

  // EFLAGS with interrupts enabled (bit 9)
  *(--stack) = 0x202;

  // CS (code segment)
  *(--stack) = 0x08;

  // EIP (entry point)
  *(--stack) = (uint32_t)entry_point;

  // General purpose registers (pushed by pusha)
  *(--stack) = 0; // EAX
  *(--stack) = 0; // ECX
  *(--stack) = 0; // EDX
  *(--stack) = 0; // EBX
  *(--stack) = 0; // ESP (ignored by popa)
  *(--stack) = 0; // EBP
  *(--stack) = 0; // ESI
  *(--stack) = 0; // EDI

  proc->esp = (uint32_t)stack;

  // Add to scheduler ready queue
  scheduler_add_process(proc);

  return proc->pid;
}

void process_terminate(uint32_t pid) {
  for (int i = 0; i < MAX_PROCESSES; i++) {
    if (process_table[i].pid == pid) {
      process_table[i].state = PROCESS_TERMINATED;
      scheduler_remove_process(&process_table[i]);

      // If terminating current process, schedule next
      if (current_process == &process_table[i]) {
        current_process = 0;
        schedule();
      }
      return;
    }
  }
}

void process_yield(void) {
  // Voluntarily give up CPU time
  if (current_process) {
    current_process->time_slice = 0;
  }
  schedule();
}

pcb_t *process_get_current(void) { return current_process; }

void process_set_current(pcb_t *proc) { current_process = proc; }

pcb_t *process_get_by_pid(uint32_t pid) {
  for (int i = 0; i < MAX_PROCESSES; i++) {
    if (process_table[i].pid == pid &&
        process_table[i].state != PROCESS_UNUSED) {
      return &process_table[i];
    }
  }
  return 0;
}

int process_get_count(void) {
  int count = 0;
  for (int i = 0; i < MAX_PROCESSES; i++) {
    if (process_table[i].state != PROCESS_UNUSED &&
        process_table[i].state != PROCESS_TERMINATED) {
      count++;
    }
  }
  return count;
}

void process_list(void) {
  vga_print("\n=== Process List ===\n");
  vga_print("PID  State     Ticks    Name\n");
  vga_print("---  -----     -----    ----\n");

  for (int i = 0; i < MAX_PROCESSES; i++) {
    if (process_table[i].state == PROCESS_UNUSED)
      continue;

    // Print PID
    char buf[16];
    int pid = process_table[i].pid;
    int j = 0;
    if (pid == 0)
      buf[j++] = '0';
    else {
      int temp = pid;
      int digits = 0;
      while (temp > 0) {
        temp /= 10;
        digits++;
      }
      j = digits;
      temp = pid;
      while (temp > 0) {
        buf[--j] = '0' + (temp % 10);
        temp /= 10;
      }
      j = digits;
    }
    buf[j] = '\0';
    vga_print(buf);
    vga_print("    ");

    // Print state
    const char *state_str;
    switch (process_table[i].state) {
    case PROCESS_READY:
      state_str = "READY   ";
      break;
    case PROCESS_RUNNING:
      state_str = "RUNNING ";
      break;
    case PROCESS_BLOCKED:
      state_str = "BLOCKED ";
      break;
    case PROCESS_TERMINATED:
      state_str = "TERMINATED";
      break;
    default:
      state_str = "UNKNOWN ";
      break;
    }
    vga_print(state_str);
    vga_print("  ");

    // Print ticks (simplified)
    uint32_t ticks = process_table[i].total_ticks;
    j = 0;
    if (ticks == 0)
      buf[j++] = '0';
    else {
      int temp = ticks;
      int digits = 0;
      while (temp > 0) {
        temp /= 10;
        digits++;
      }
      j = digits;
      temp = ticks;
      while (temp > 0) {
        buf[--j] = '0' + (temp % 10);
        temp /= 10;
      }
      j = digits;
    }
    buf[j] = '\0';
    vga_print(buf);
    vga_print("    ");

    // Print name
    vga_print(process_table[i].name);
    vga_print("\n");
  }
}

// Get process table for scheduler
pcb_t *process_get_table(void) { return process_table; }
