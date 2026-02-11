#include <stdio.h>
#include "cpu.h"
#include "kernel.h"

int main(int argc, char *argv[]) {
	if (argc != 2) {
		printf("Usage: %s program.bin\n", argv[0]);
		return 1;
	}

	CPU cpu;
	init_cpu(&cpu);

	if(!load_program(&cpu, argv[1], 0x2000)) {
		return 1;
	}

	run(&cpu);

	printf("\nExecution finished\n");
	printf("A=%d B=%d C=%d D=%d\n", cpu.reg[0], cpu.reg[1], cpu.reg[2], cpu.reg[3]);

	printf("Cycles: %lu\n", cpu.cycles);

	return 0;
}
