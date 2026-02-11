#include <stdio.h>
#include <string.h>
#include "cpu.h"
#include "kernel.h"

uint8_t fetch(CPU *cpu){
        if (cpu->pc >= MEM_SIZE) {
                printf("PC out of bounds\n");
                cpu->running = false;
                return 0;
        }
        return cpu->memory[cpu->pc++];
}

void update_zero_flag(CPU *cpu, uint8_t result){
        if(result == 0){
                cpu->flags |= 0x01;
        }
        else{
                cpu->flags &= ~0x01;
        }
}

bool valid_register(CPU *cpu, uint8_t r) {
        if (r >= 4) {
                printf("Invalid register index: %u\n", r);
                cpu->running = false;
                return false;
        }
        return true;
}

void push16(CPU *cpu, uint16_t value) {
        if(cpu->sp <= STACK_BOTTOM + 1) {
                printf("Stack Overflow on push16\n");
                cpu->running = false;
                return;
        }

        cpu->memory[cpu->sp--] = (value >> 8) & 0xFF;
        cpu->memory[cpu->sp--] = value & 0xFF;
}

void execute(CPU *cpu, uint8_t opcode){
	switch(opcode) {
		case 0x00: //NOP
			break;

		case 0x01: { //LDI R, imm
			uint8_t r = fetch(cpu);
			uint8_t value = fetch(cpu);
			if (!valid_register(cpu, r)) break;
			cpu->reg[r] = value;
			update_zero_flag(cpu, value);
			break;
		}

		case 0x02: { // ADD R1, R2
			uint8_t r1 = fetch(cpu);
			uint8_t r2 = fetch(cpu);
			if (!valid_register(cpu, r1) || !valid_register(cpu, r2)) break;
			uint8_t result = cpu->reg[r1] + cpu->reg[r2];
			cpu->reg[r1] = result;
			update_zero_flag(cpu, result);
			break;
		}

		case 0x03: { // SUB R1, R2
			uint8_t r1 = fetch(cpu);
			uint8_t r2 = fetch(cpu);
			if (!valid_register(cpu, r1) || !valid_register(cpu, r2)) break;
			uint8_t result = cpu->reg[r1] - cpu->reg[r2];
			cpu->reg[r1] = result;
			update_zero_flag(cpu, result);
			break;
		}

		case 0x04: { // MUL R1, R2
			uint8_t r1 = fetch(cpu);
			uint8_t r2 = fetch(cpu);
			if(!valid_register(cpu, r1) || !valid_register(cpu, r2)) break;

			uint16_t result = cpu->reg[r1] * cpu->reg[r2];
			cpu->reg[r1] = (uint8_t)(result & 0xFF);

			update_zero_flag(cpu, cpu->reg[r1]);
			break;
		}

		case 0x05: { // DIV R1, R2
			uint8_t r1 = fetch(cpu);
                        uint8_t r2 = fetch(cpu);
                        if(!valid_register(cpu, r1) || !valid_register(cpu, r2)) break;
			
			if (cpu->reg[r2] == 0) {
				printf("Divisio by Zero\n");
				cpu->running = false;
				break;
			}

			cpu->reg[r1] = cpu->reg[r1] / cpu->reg[r2];

                        update_zero_flag(cpu, cpu->reg[r1]);
                        break;
		}

		case 0x06: { // JMP addr
			uint8_t low = fetch(cpu);
			uint8_t high = fetch(cpu);
			cpu->pc = (high << 8) | low;
			break;
		}

		case 0x07: { // JZ addr
			uint8_t low = fetch(cpu);
			uint8_t high = fetch(cpu);
			uint16_t addr = (high << 8) | low;

			if (cpu->flags & 0x01) {
				cpu->pc = addr;
			}
			break;
		}

		case 0x08: { // PUSH R
			uint8_t r = fetch(cpu);
			if (!valid_register(cpu, r)) break;
			if (cpu->sp <= STACK_BOTTOM) {
				printf("Stack Overflow!\n");
				cpu->running = false;
				break;
			}
			cpu->memory[cpu->sp] = cpu->reg[r];
			cpu->sp--;
			break;
		}

		case 0x09: { // POP R
			uint8_t r = fetch(cpu);
			if (!valid_register(cpu, r)) break;
			if (cpu->sp >= STACK_TOP) {
				printf("Stack Underflow!\n");
				cpu->running = false;
				break;
			}
			cpu->sp++;
			cpu->reg[r] = cpu->memory[cpu->sp];
			update_zero_flag(cpu, cpu->reg[r]);
			break;
		}

		case 0x0A: { // CALL addr
			uint8_t low = fetch(cpu);
			uint8_t high = fetch(cpu);
			uint16_t addr = (high << 8) | low;

			push16(cpu, cpu->pc);
			if (!cpu->running) break;

			cpu->pc = addr;
			break;
		}

		case 0x0B:{ // RET
			if (cpu->sp + 2 > STACK_TOP) {
				printf("Stack Underflow on RET!\n");
				cpu->running = false;
				break;
			}

			cpu->sp++;
			uint8_t low = cpu->memory[cpu->sp];

			cpu->sp++;
			uint8_t high = cpu->memory[cpu->sp];

			cpu->pc = (high << 8) | low;

			break;
		}

		case 0x0C: { // INT Handler
			uint8_t id = fetch(cpu);
			
			push16(cpu, cpu->pc);

			if (!cpu->running) break;
			
			bool prev_mode = cpu->kernel_mode;
			cpu->kernel_mode = true;

			if (id == 0x00) {
				scheduler(cpu);
			}
			else if (id == 0x01) {
				yield_handler(cpu);
			}
			else if (id == 0x80) {
				syscall_handler(cpu);
			}
			else {
				printf("Unknown interrupt ID: %u\n", id);
				cpu->running = false;
			}

			cpu->kernel_mode = prev_mode;
			break;
		}

		case 0x0D: { // LDA R, addr
			uint8_t r = fetch(cpu);
			uint8_t low = fetch(cpu);
			uint8_t high = fetch(cpu);
			uint16_t addr = (high << 8) | low;
			if (!valid_register(cpu, r)) break;
			if (!check_memory_access(cpu, addr, false)) break;
			printf("Kernel Mode: %d\n", cpu->kernel_mode);
			cpu->reg[r] = cpu->memory[addr];
			update_zero_flag(cpu, cpu->reg[r]);
			break;
		}

		case 0x0E: { // STA R, addr
			uint8_t r = fetch(cpu);
			uint8_t low = fetch(cpu);
			uint8_t high = fetch(cpu);
			uint16_t addr = (high << 8) | low;
			if (!valid_register(cpu, r)) break;
			if (!check_memory_access(cpu, addr, true)) break;

			cpu->memory[addr] = cpu->reg[r];
			break;
		}

		case 0x0F: { // IRET
			if (cpu->sp + 2 > STACK_TOP) {
				printf("Stack Underflow on IRET!\n");
				cpu->running = false;
				break;
			}

			cpu->sp++;
			uint8_t low = cpu->memory[cpu->sp];

			cpu->sp++;
			uint8_t high = cpu->memory[cpu->sp];

			cpu->pc = (high << 8) | low;
			break;

		}

		case 0x10: // CLI (Clear Interrupt Flag)
			   cpu->interrupts_enabled = false;
			   break;
		
		case 0x11: // STI (Set Interrupt Flag)
			   cpu->interrupts_enabled = true;
			   break;

		case 0x12: // HLT
			   cpu->running = false;
			   break;

		case 0x13: {
			uint8_t r1 = fetch(cpu);
			uint8_t r2 = fetch(cpu);
			if(!valid_register(cpu, r1) || !valid_register(cpu, r2)) break;

			cpu->reg[r1] = cpu->reg[r2];
			break;
		}

		default:
			   printf("Unknown opcode: %02X\n", opcode);
			   cpu->running = false;

	}	
}

void run(CPU *cpu) {
	cpu->running = true;

	while(cpu->running) {
		if(cpu->interrupts_enabled && cpu->timer_counter == 0) {
			trigger_timer_interrupt(cpu);
			cpu->timer_counter = cpu->timer_reload;
		}
		uint8_t opcode = fetch(cpu);
		execute(cpu, opcode);
		cpu->cycles++;
		cpu->timer_counter--;
	}
}

void init_cpu(CPU *cpu) {
	cpu->pc = 0;
	cpu->sp = STACK_TOP;
	cpu->flags = 0;
	cpu->running = false;
	cpu->cycles = 0;
	cpu->timer_reload = 10;
	cpu->timer_counter = cpu->timer_reload;
	cpu->interrupts_enabled = true;
	cpu->kernel_mode = false;
	for(int i = 0; i < 4; i++) {
		cpu->reg[i] = 0;
	}
	memset(cpu->memory, 0, MEM_SIZE);

}

void trigger_timer_interrupt(CPU *cpu) {
	if(!cpu->running) return;
	cpu->kernel_mode = true;
	yield_handler(cpu);
	cpu->kernel_mode = false;
}

bool load_program(CPU *cpu, const char *filename, uint16_t load_addr) {
	FILE *f = fopen(filename, "rb");
	if (!f) {
		printf("Cannot open %s\n", filename);
		return false;
	}

	size_t read = fread(&cpu->memory[load_addr], 1, MEM_SIZE - load_addr, f);
	fclose(f);

	printf("Loaded %zu bytes at 0x%04X\n", read, load_addr);

	cpu->pc = load_addr;
	return true;
}

