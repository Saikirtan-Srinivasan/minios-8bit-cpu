#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LINES 1000
#define MAX_LABELS 356
#define MAX_OUTPUT 65536

typedef struct {
	char name[32];
	int address;
} Label;

Label labels[MAX_LABELS];
int label_count = 0;

unsigned char output[MAX_OUTPUT];
int output_size = 0;

int get_register(char* token) {
	if (strcmp(token, "A") == 0) return 0;
	if (strcmp(token, "B") == 0) return 1;
	if (strcmp(token, "C") == 0) return 2;
	if (strcmp(token, "D") == 0) return 3;
	return -1;
}

int find_label(char *name) {
	for(int i = 0; i < label_count; i++) {
		if (strcmp(labels[i].name, name) == 0)
			return labels[i].address;
	}
	return -1;
}

void add_label(char *name, int addr) {
	strcpy(labels[label_count].name, name);
	labels[label_count].address = addr;
	label_count++;
}

void trim(char *str) {
	while(isspace(*str)) {
		memmove(str, str+1, strlen(str));
	}

	int len = strlen(str);
	while(len > 0 && isspace((unsigned char)str[len-1])) {
		str[len - 1] ='\0';
		len--;
	}
}

int instruction_size(char *line) {
	if (strncmp(line, "LDI", 3) == 0) return 3;
	if (strncmp(line, "ADD", 3) == 0) return 3;
	if (strncmp(line, "SUB", 3) == 0) return 3;
	if (strncmp(line, "MUL", 3) == 0) return 3;
	if (strncmp(line, "DIV", 3) == 0) return 3;
	if (strncmp(line, "MOV", 3) == 0) return 3;
	if (strncmp(line, "JMP", 3) == 0) return 3;
	if (strncmp(line, "JZ", 2) == 0) return 3;
	if (strncmp(line, "CALL", 4) == 0) return 3;
	if (strncmp(line, "PUSH", 4) == 0) return 2;
	if (strncmp(line, "POP", 3) == 0) return 2;
	if (strncmp(line, "INT", 3) == 0) return 2;
	if (strncmp(line, "HLT", 3) == 0) return 1;
	if (strncmp(line, "RET", 3) == 0) return 1;
	if (strncmp(line, "IRET", 4) == 0) return 1;
	if (strncmp(line, "CLI", 3) == 0) return 1;
	if (strncmp(line, "STI", 3) == 0) return 1;
	if (strncmp(line, "LDA", 3) == 0) return 4;
	if (strncmp(line, "STA", 3) == 0) return 4;

	return 0;
}

void first_pass(FILE *fp) {
	char line[256];
	int addr = 0;

	while(fgets(line, sizeof(line), fp)) {
		trim(line);
		if(strlen(line) == 0) continue;

		if(strchr(line, ':')) {
			char *colon = strchr(line, ':');
			*colon = '\0';
			add_label(line, addr);
		} else {
			addr += instruction_size(line);
		}
	}
}

void emit_byte(unsigned char b) {
	output[output_size++] = b;
}

void second_pass(FILE *fp) {
	char line[256];

	while (fgets(line, sizeof(line), fp)) {
		trim(line);
		if (strlen(line) == 0) continue;
		if (strchr(line, ':')) continue;

		char *token = strtok(line, " ,\n");

		if(strcmp(token, "LDI") == 0) {
			emit_byte(0x01);
			char *r = strtok(NULL, " ,\n");
			char *val = strtok(NULL, " ,\n");
			emit_byte(get_register(r));
			emit_byte(atoi(val));
		}

		else if (strcmp(token, "ADD") == 0) {
			emit_byte(0x02);
			emit_byte(get_register(strtok(NULL, " ,\n")));
			emit_byte(get_register(strtok(NULL, " ,\n")));
		}

		else if (strcmp(token, "SUB") == 0) {
                        emit_byte(0x03);
                        emit_byte(get_register(strtok(NULL, " ,\n")));
                        emit_byte(get_register(strtok(NULL, " ,\n")));
                }

		else if (strcmp(token, "MUL") == 0) {
                        emit_byte(0x04);
                        emit_byte(get_register(strtok(NULL, " ,\n")));
                        emit_byte(get_register(strtok(NULL, " ,\n")));
                }

		else if (strcmp(token, "DIV") == 0) {
                        emit_byte(0x05);
                        emit_byte(get_register(strtok(NULL, " ,\n")));
                        emit_byte(get_register(strtok(NULL, " ,\n")));
                }

		else if (strcmp(token, "MOV") == 0) {
                        emit_byte(0x13);
                        emit_byte(get_register(strtok(NULL, " ,\n")));
                        emit_byte(get_register(strtok(NULL, " ,\n")));
                }

		else if (strcmp(token, "JMP") == 0) {
			emit_byte(0x06);
			int addr = find_label(strtok(NULL, " ,\n"));
			emit_byte(addr & 0xFF);
			emit_byte((addr >> 8) & 0xFF);
		}

		else if (strcmp(token, "JZ") == 0) {
                        emit_byte(0x07);
                        int addr = find_label(strtok(NULL, " ,\n"));
                        emit_byte(addr & 0xFF);
                        emit_byte((addr >> 8) & 0xFF);
		}

		else if (strcmp(token, "INT") == 0) {
		    emit_byte(0x0C);
		    char *id = strtok(NULL, " ,\n");
		    emit_byte((unsigned char)strtol(id, NULL, 0));
		}

		else if (strcmp(token, "LDA") == 0) {
		    emit_byte(0x0D);
		    emit_byte(get_register(strtok(NULL, " ,\n")));

		    char *addr = strtok(NULL, " ,\n");
		    int value = (int)strtol(addr, NULL, 0);   // supports 0x hex

		    emit_byte(value & 0xFF);
		    emit_byte((value >> 8) & 0xFF);
		}

		else if (strcmp(token, "STA") == 0) {
		    emit_byte(0x0E);
		    emit_byte(get_register(strtok(NULL, " ,\n")));
	
		    char *addr = strtok(NULL, " ,\n");
		    int value = (int)strtol(addr, NULL, 0);

		    emit_byte(value & 0xFF);
		    emit_byte((value >> 8) & 0xFF);
		}


		else if (strcmp(token, "HLT") == 0){ emit_byte(0x12);}
		else if (strcmp(token, "RET") == 0){ emit_byte(0x0B);}
		else if (strcmp(token, "IRET") == 0){ emit_byte(0x0F);}
		else if (strcmp(token, "CLI") == 0){ emit_byte(0x10);}
		else if (strcmp(token, "STI") == 0){ emit_byte(0x11);}
	}
}

int main(int argc, char *argv[]) {
	if (argc != 3) {
		printf("Usage: assembler input.asm output.bin\n");
		return 1;
	}

	FILE *fp = fopen(argv[1], "r");
	if (!fp) {
		printf("Cannot open input file\n");
		return 1;
	}

	first_pass(fp);
	rewind(fp);
	second_pass(fp);
	fclose(fp);

	FILE *out = fopen(argv[2], "wb");
	fwrite(output, 1, output_size, out);
	fclose(out);

	printf("Assembled %d bytes.\n", output_size);
	return 0;

}
