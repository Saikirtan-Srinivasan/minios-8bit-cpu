#include <stdio.h>
#include "kernel.h"

TCB tasks[MAX_TASKS];
int current_task = 0;

void save_context(CPU *cpu, TCB *task) {
	task->pc = cpu->pc;
	task->sp = cpu->sp;
	task->flags = cpu->flags;
	for(int i = 0; i < 4; i++) {
		task->reg[i] = cpu->reg[i];
	}
}

void restore_context(CPU *cpu, TCB *task) {
	cpu->pc = task->pc;
	cpu->sp = task->sp;
	cpu->flags = task->flags;
	for(int i = 0; i < 4; i++){
		cpu->reg[i] = task->reg[i];
	}
}

void scheduler(CPU *cpu) { 
	save_context(cpu, &tasks[current_task]);
	
	if (tasks[current_task].state == TASK_RUNNING)
		tasks[current_task].state = TASK_READY;

	int highest = -1;
	int next = current_task;

	for(int i = 0; i < MAX_TASKS; i++) {
		if (tasks[i].state == TASK_READY) {
			if (tasks[i].priority > highest) {
				highest = tasks[i].priority;
				next = i;
			}
		}
	}

	current_task = next;
	tasks[current_task].state = TASK_RUNNING;

	restore_context(cpu, &tasks[current_task]);
}

void yield_handler(CPU *cpu) {
	scheduler(cpu);
}

void block_task(int id) {
	tasks[id].state = TASK_BLOCKED;
}

void unblock_task(int id) {
	tasks[id].state = TASK_READY;
}

void syscall_handler(CPU *cpu) {
	switch(cpu->reg[0]) {
		case 0: // SYS_EXIT
			cpu->running = false;
			break;
		case 1: // SYS_PRITN_CHAR
			putchar(cpu->reg[1]);
			break;
		case 2: // SYS_PRITN_INT
			printf("%d", cpu->reg[1]);
			break;
		case 3: { // SYS_PRINT_STRING
			uint16_t addr = cpu->reg[1];
			if(!check_memory_access(cpu, addr, false))
				break;
			while(cpu->memory[addr] != 0) {
				putchar(cpu->memory[addr]);
				addr++;
			}
			break;
		}
		case 4:
			cpu->reg[0] = getchar();
			break;
		case 5:
			scheduler(cpu);
			break;
		default:
			printf("Unknown syscall\n");
			cpu->running = false;
	}
}

bool check_memory_access(CPU *cpu, uint16_t addr, bool write) {
        if (cpu->kernel_mode)
                return true;

        if (addr < 0x2000) {
                printf("Memory Protection Fault at 0x%04X\n", addr);
                cpu->running = false;
                return false;
        }

        return true;
}
