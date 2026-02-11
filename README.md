# 8-bit CPU + Mini Kernel Simulation (C)

A fully software-implemented 8-bit CPU with interrupt handling, privilege separation, memory protection, preemptive scheduling, and a custom assembler.

This project simulates core operating system concepts on top of a custom instruction set architecture (ISA), entirely in userspace using C.

---

## Overview

This repository implements:

- Custom 8-bit CPU
- 64KB addressable memory
- Stack + CALL/RET
- Interrupt handling (software + timer)
- Syscall interface (`INT 0x80`)
- Kernel/User mode separation
- Memory protection enforcement
- Preemptive scheduler
- Priority-based task switching
- Custom assembler
- Binary loader

This is not an emulator of an existing CPU.  
It is a self-designed architecture and execution model.

---

## Architecture

### CPU

- 4 General-purpose registers: A, B, C, D (8-bit)
- 16-bit PC (Program Counter)
- 16-bit SP (Stack Pointer)
- Zero flag
- Kernel mode flag
- Interrupt enable flag
- Timer interrupt (cycle-based)

### Memory Layout

| Address Range | Purpose |
|--------------|----------|
| 0x0000–0x1FFF | Kernel reserved |
| 0x2000–0xEFFF | User program space |
| 0xF000–0xFFFE | Stack region |

User-mode programs cannot access kernel memory.

---

## Instruction Set

### Data Movement

- `LDI R, imm`
- `MOV R1, R2`
- `LDA R, addr`
- `STA R, addr`
- `PUSH R`
- `POP R`

### Arithmetic

- `ADD R1, R2`
- `SUB R1, R2`
- `MUL R1, R2`
- `DIV R1, R2`

### Control Flow

- `JMP addr`
- `JZ addr`
- `CALL addr`
- `RET`
- `HLT`

### Interrupts

- `INT id`
- `IRET`
- `CLI`
- `STI`

---

## Interrupt IDs

| ID     | Purpose              |
|--------|----------------------|
| 0x00   | Scheduler interrupt  |
| 0x01   | Yield                |
| 0x80   | Syscall interface    |

---

## Syscalls (`INT 0x80`)

Register A contains syscall number.

| Syscall ID | Description |
|------------|------------|
| 0 | Exit program |
| 1 | Print character (B) |
| 2 | Print integer (B) |
| 3 | Print null-terminated string (address in B) |
| 4 | Read character |
| 5 | Yield |

Example:

```asm
LDI A, 1
LDI B, 72
INT 0x80

LDI A, 0
INT 0x80
