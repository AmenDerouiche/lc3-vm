# LC-3 Virtual Machine

[![build-and-test](https://github.com/AmenDerouiche/lc3-vm/actions/workflows/build.yml/badge.svg)](https://github.com/AmenDerouiche/lc3-vm/actions/workflows/build.yml)

A virtual machine for the **LC-3**, a 16-bit educational computer architecture, written from scratch in C.
It emulates the CPU, memory and keyboard of the LC-3 and runs real LC-3 programs, such as the games **2048** and **Rogue**.

![2048 running on the VM](screenshots/2048.png)

## Features

- **Full instruction set**: all 14 LC-3 instructions (ADD, AND, NOT, BR, JMP, JSR, LD, LDI, LDR, LEA, ST, STI, STR, TRAP)
- **Fetch–decode–execute loop**, the same cycle a real CPU runs
- **Instruction decoding with bitwise operations**: every field (registers, modes, offsets) is extracted with shifts and masks
- **Condition flags** (negative, zero, positive) used for conditional branching
- **TRAP routines** for input and output: `GETC`, `OUT`, `PUTS`, `IN`, `PUTSP`, `HALT`
- **Memory-mapped keyboard registers** (`KBSR` at `0xFE00`, `KBDR` at `0xFE02`) with non-blocking input
- **Raw terminal mode**: keys reach the program instantly, without Enter, and the terminal is restored on exit or Ctrl+C
- **Program loader** for `.obj` files, with big-endian to little-endian conversion

## Build and run

Requirements: Linux, `gcc`, `make`.

```bash
git clone https://github.com/AmenDerouiche/lc3-vm.git
cd lc3-vm
make              # build the VM
make run-2048     # play 2048 (w/a/s/d to move)
make run-rogue    # play Rogue
make clean        # remove the build
```

To run any other LC-3 program:

```bash
./lc3 path/to/program.obj
```

## How it works

The LC-3 has **65,536 memory locations** of 16 bits each, **8 general-purpose registers** (R0–R7), a **program counter** (PC) and a **condition register** (COND).

The VM runs one loop over and over:

1. **Fetch**: read the 16-bit instruction at the address in the PC, then move the PC forward
2. **Decode**: the top 4 bits are the opcode; the remaining 12 bits are split into fields with shifts and masks
3. **Execute**: a `switch` on the opcode runs the matching instruction

Example: `0x1261` is decoded as

```
0001 001 001 1 00001
 ADD  R1  R1  imm  #1     →  R1 = R1 + 1
```

All memory access goes through two functions, `mem_read` and `mem_write`. This makes it possible to emulate **memory-mapped I/O**: when a program reads the keyboard status address, the VM checks the real keyboard at that moment, the same way a microcontroller exposes hardware through register addresses.

## What I learned

- **How a CPU executes code**: registers, the program counter, instruction decoding and condition flags, implemented by hand
- **Bit manipulation in C**: extracting bit fields with `>>` and `&`, setting and testing flags, which is everyday work in embedded firmware
- **Two's complement and sign extension**: turning 5-, 6-, 9- and 11-bit signed fields into correct 16-bit values
- **PC-relative addressing**: offsets are counted from the *next* instruction, because the PC is incremented during fetch
- **16-bit arithmetic pitfalls**: integer promotion in C, and why addresses must be stored back into `uint16_t` before indexing memory
- **Endianness**: program files are big-endian, x86 is little-endian, so every word is byte-swapped when loading
- **Memory-mapped I/O**: hardware exposed as memory addresses, the same model used by microcontrollers such as the STM32
- **Low-level Linux I/O**: raw terminal mode with `termios`, non-blocking input with `select`, and restoring state on `SIGINT`
- **Tooling**: building with a Makefile, compiling with `-Wall -Wextra`, and versioning step by step with Git

## Project structure

```
lc3-vm/
├── lc3.c          # the virtual machine
├── Makefile       # build and run targets
├── 2048.obj       # LC-3 program: 2048 game
├── rogue.obj      # LC-3 program: Rogue game
└── screenshots/   # images for this README
```

## Credits

Based on the tutorial [Write your Own Virtual Machine](https://www.jmeiners.com/lc3-vm/) by Justin Meiners and Ryan Pendleton.
The `2048.obj` and `rogue.obj` programs come from that tutorial.
