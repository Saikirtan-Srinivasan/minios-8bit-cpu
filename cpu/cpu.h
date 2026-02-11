#ifndef CPU_H
#define CPU_H

#include <stdint.h>
#include <stdbool.h>

#define MEM_SIZE 65536
#define STACK_TOP 0xFFFE
#define STACK_BOTTOM 0xF000

typedef struct {
	uint8_t reg[4];
	uint16_t pc;
	uint16_t sp;
	uint8_t flags;
	uint8_t memory[MEM_SIZE];
	uint64_t cycles;
	uint32_t timer_reload;
	uint32_t timer_counter;
	bool running;
	bool interrupts_enabled;
	bool kernel_mode;
} CPU;

void init_cpu(CPU *cpu);
void run(CPU *cpu);
uint8_t fetch(CPU *cpu);
void execute(CPU *cpu, uint8_t opcode);

void push16(CPU *cpu, uint16_t value);

bool valid_register(CPU *cpu, uint8_t r);
void update_zero_flag(CPU *cpu, uint8_t result);

void trigger_timer_interrupt(CPU *cpu);

bool load_program(CPU *cpu, const char *filename, uint16_t load_addr);



#endif
