#ifndef KERNEL_H
#define KERNEL_H

#include "cpu.h"

#define MAX_TASKS 2
#define TASK_READY 0
#define TASK_RUNNING 1
#define TASK_BLOCKED 2

typedef struct {
	uint16_t pc;
	uint16_t sp;
	uint8_t reg[4];
	uint8_t flags;
	uint16_t stack_base;
	uint16_t stack_limit;
	int state;
	int priority;
} TCB;

extern TCB tasks[MAX_TASKS];
extern int current_task;

void save_context(CPU *cpu, TCB *task);
void restore_context(CPU *cpu, TCB *task);
void scheduler(CPU *cpu);
void yield_handler(CPU *cpu);
void block_task(int id);
void unblock_task(int id);
void syscall_handler(CPU *cpu);
bool check_memory_access(CPU *cpu, uint16_t addr, bool write);

#endif
