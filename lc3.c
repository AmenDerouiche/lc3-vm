#include <stdio.h>
#include <stdint.h>
#include <sys/select.h>
#include <unistd.h>
#include <termios.h>
#include <signal.h>
#include <stdlib.h>

#define MEMORY_MAX (1 << 16)
uint16_t memory[MEMORY_MAX];

typedef enum
{
    R_R0,
    R_R1,
    R_R2,
    R_R3,
    R_R4,
    R_R5,
    R_R6,
    R_R7,
    R_PC,
    R_COND,
    R_COUNT
} reg_name_t;

uint16_t reg[R_COUNT];

typedef enum
{
    FL_POS = (1 << 0),
    FL_ZRO = (1 << 1),
    FL_NEG = (1 << 2),
} cond_flag_t;

enum
{
    PC_START = 0x3000
};

typedef enum
{
    OP_BR,
    OP_ADD,
    OP_LD,
    OP_ST,
    OP_JSR,
    OP_AND,
    OP_LDR,
    OP_STR,
    OP_RTI,
    OP_NOT,
    OP_LDI,
    OP_STI,
    OP_JMP,
    OP_RES,
    OP_LEA,
    OP_TRAP
} opcode_t;

enum
{
    TRAP_GETC = 0x20,
    TRAP_OUT = 0x21,
    TRAP_PUTS = 0x22,
    TRAP_IN = 0x23,
    TRAP_PUTSP = 0x24,
    TRAP_HALT = 0x25
};

enum
{
    MR_KBSR = 0xFE00,
    MR_KBDR = 0xFE02
};

uint16_t sign_extend(uint16_t x, int bit_count)
{
    uint16_t msb_bit = (x >> (bit_count - 1)) & 0x1;
    if (msb_bit == 0)
        return x;
    else
    {
        return (0xffff << bit_count) | x;
    }
}

void update_flags(uint16_t r)
{
    if (reg[r] == 0x0)
    {
        reg[R_COND] = FL_ZRO;
    }
    else if ((reg[r] >> 15) == 1)
    {
        reg[R_COND] = FL_NEG;
    }
    else
        reg[R_COND] = FL_POS;
}
void mem_write(uint16_t address, uint16_t value)
{
    memory[address] = value;
}

uint16_t check_key(void)
{
    fd_set readfds;
    FD_ZERO(&readfds);
    FD_SET(STDIN_FILENO, &readfds);

    struct timeval timeout = {0, 0};
    return select(1, &readfds, NULL, NULL, &timeout) != 0;
}

uint16_t mem_read(uint16_t address)
{
    if (address == MR_KBSR)
    {
        if (check_key())
        {
            memory[MR_KBSR] = (1 << 15);
            memory[MR_KBDR] = getchar();
        }
        else
        {
            memory[MR_KBSR] = 0;
        }
    }
    return memory[address];
}

uint16_t swap16(uint16_t x)
{
    uint16_t L = x << 8;
    uint16_t H = x >> 8;
    return L | H;
}

struct termios original_tio;

void disable_input_buffering(void)
{
    tcgetattr(STDIN_FILENO, &original_tio);     /* save current settings */
    struct termios new_tio = original_tio;      /* copy them */
    new_tio.c_lflag &= ~ICANON & ~ECHO;         /* turn off line mode and echo */
    tcsetattr(STDIN_FILENO, TCSANOW, &new_tio); /* apply now */
}

void restore_input_buffering(void)
{
    tcsetattr(STDIN_FILENO, TCSANOW, &original_tio);
}

void handle_interrupt(int signal)
{
    restore_input_buffering();
    printf("\n");
    exit(-2);
}

int read_image(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file)
    {
        return 0;
    }

    /* the first number is the origin: where the program goes in memory */
    uint16_t origin;
    fread(&origin, sizeof(origin), 1, file);
    origin = swap16(origin);

    /* read the rest of the file straight into memory, starting at origin */
    size_t max_read = MEMORY_MAX - origin;
    uint16_t *p = &memory[origin];
    size_t read = fread(p, sizeof(uint16_t), max_read, file);

    /* fix the byte order of every number we read */
    for (size_t i = 0; i < read; i++)
    {
        p[i] = swap16(p[i]);
    }

    fclose(file);
    return 1;
}

int main(int argc, const char *argv[])

{
    if (argc < 2)
    {
        printf("Usage ./lc3 program.obj\n");
        return 2;
    }
    if (read_image(argv[1]) == 0)
    {
        printf("failed to load image");
        return 1;
    }
    signal(SIGINT, handle_interrupt);
    disable_input_buffering();

    reg[R_COND] = FL_ZRO;
    reg[R_PC] = PC_START;
    int running = 1;
    while (running)
    {
        uint16_t instr = mem_read(reg[R_PC]);
        reg[R_PC]++;
        uint16_t op = instr >> 12;
        switch (op)
        {
        case OP_BR:
        {
            uint16_t cond_flag = (instr >> 9) & 0x7;
            uint16_t pc_offset = sign_extend((instr & 0x1ff), 9);
            if ((reg[R_COND] & cond_flag) != 0)
            {
                reg[R_PC] += pc_offset;
            }
        }

        break;
        case OP_ADD:
        {
            uint16_t r0 = (instr >> 9) & 0x7;
            uint16_t r1 = (instr >> 6) & 0x7;
            uint16_t imm_flag = (instr >> 5) & 0x1;
            if (imm_flag == 1)
            {
                uint16_t imm5 = instr & 0x1f;
                uint16_t value = sign_extend(imm5, 5);
                reg[r0] = reg[r1] + value;
            }
            else
            {
                uint16_t r2 = instr & 0x7;
                reg[r0] = reg[r1] + reg[r2];
            }
            update_flags(r0);
        }
        break;
        case OP_LD:
        {
            uint16_t r0 = (instr >> 9) & 0x7;
            uint16_t PCoffset = sign_extend((instr & 0x1ff), 9);
            uint16_t address = reg[R_PC] + PCoffset;
            reg[r0] = mem_read(address);
            update_flags(r0);
        }
        break;
        case OP_ST:
        {
            uint16_t r0 = (instr >> 9) & 0x7;
            uint16_t PCoffset = sign_extend((instr & 0x1ff), 9);
            uint16_t address = PCoffset + reg[R_PC];
            mem_write(address, reg[r0]);
        }
        break;
        case OP_JSR:
        {
            reg[R_R7] = reg[R_PC];
            uint16_t long_flag = (instr >> 11) & 0x1;
            if (long_flag)
            {
                uint16_t PCoffset11 = sign_extend((instr) & 0x7ff, 11);
                reg[R_PC] += PCoffset11;
            }
            else
            {
                uint16_t BaseR = (instr >> 6) & 0x7;
                reg[R_PC] = reg[BaseR];
            }
        }
        break;
        case OP_AND:
        {
            uint16_t r0 = (instr >> 9) & 0x7;
            uint16_t r1 = (instr >> 6) & 0x7;
            uint16_t imm_flag = (instr >> 5) & 0x1;
            if (imm_flag == 1)
            {
                uint16_t imm5 = instr & 0x1f;
                uint16_t value = sign_extend(imm5, 5);
                reg[r0] = reg[r1] & value;
            }
            else
            {
                uint16_t r2 = instr & 0x7;
                reg[r0] = reg[r1] & reg[r2];
            }
            update_flags(r0);
        }
        break;
        case OP_LDR:
        {
            uint16_t destiR = (instr >> 9) & 0x7;
            uint16_t sourR = (instr >> 6) & 0x7;
            uint16_t PCoffset = sign_extend(instr & 0x3f, 6);
            uint16_t address = reg[sourR] + PCoffset;
            reg[destiR] = mem_read(address);
            update_flags(destiR);
        }
        break;
        case OP_STR:
        {
            uint16_t sourR = (instr >> 9) & 0x7;
            uint16_t baseR = (instr >> 6) & 0x7;
            uint16_t offset = sign_extend((instr & 0x3f), 6);
            uint16_t address = offset + reg[baseR];
            mem_write(address, reg[sourR]);
        }
        break;
        case OP_NOT:
        {
            uint16_t r0 = (instr >> 9) & 0x7;
            uint16_t r1 = (instr >> 6) & 0x7;
            reg[r0] = ~(reg[r1]);
            update_flags(r0);
        }
        break;
        case OP_LDI:
        {
            uint16_t r0 = (instr >> 9) & 0x7;
            uint16_t PCoffset = sign_extend(instr & 0x1ff, 9);
            uint16_t address = reg[R_PC] + PCoffset;
            uint16_t value = mem_read(address);
            reg[r0] = mem_read(value);
            update_flags(r0);
        }
        break;
        case OP_JMP:
        {
            uint16_t baseR = (instr >> 6) & 0x7;
            reg[R_PC] = reg[baseR];
        }
        break;
        case OP_LEA:
        {
            uint16_t destiR = (instr >> 9) & 0x7;
            uint16_t offset = sign_extend(instr & 0x1ff, 9);
            uint16_t address = offset + reg[R_PC];
            reg[destiR] = address;
            update_flags(destiR);
        }
        break;
        case OP_STI:
        {
            uint16_t sourR = (instr >> 9) & 0x7;
            uint16_t PCoffset = sign_extend(instr & 0x1ff, 9);
            uint16_t address = PCoffset + reg[R_PC];
            uint16_t value = mem_read(address);
            mem_write(value, reg[sourR]);
        }
        break;
        case OP_TRAP:
        {
            reg[R_R7] = reg[R_PC];
            uint16_t trap_code = (instr & 0xff);
            switch (trap_code)
            {
            case (TRAP_GETC):
            {
                uint16_t ch;
                ch = getchar();
                reg[R_R0] = ch;
                update_flags(R_R0);
            }
            break;
            case (TRAP_OUT):
            {
                putc((char)reg[R_R0], stdout);
                fflush(stdout);
            }
            break;
            case (TRAP_PUTS):
            {
                uint16_t current_address = reg[R_R0];
                while (mem_read(current_address) != 0)
                {
                    printf("%c", (char)mem_read(current_address));
                    current_address += 1;
                }
                fflush(stdout);
            }
            break;
            case (TRAP_IN):
            {
                printf("Enter a character: ");
                fflush(stdout);
                uint16_t ch = getchar();
                printf("%c", (char)ch);
                fflush(stdout);
                reg[R_R0] = ch;
                update_flags(R_R0);
            }
            break;
            case (TRAP_PUTSP):
            {
                uint16_t add = reg[R_R0];
                while (mem_read(add) != 0)
                {
                    uint16_t L = mem_read(add) & 0xFF;
                    uint16_t H = mem_read(add) >> 8;
                    printf("%c", (char)L);
                    if (H != 0)
                    {
                        printf("%c", (char)H);
                    }
                    add += 1;
                }
                fflush(stdout);
            }
            break;
            case (TRAP_HALT):
            {
                printf("HALT\n");
                fflush(stdout);
                running = 0;
            }
            break;
            }
        }
        break;
        case OP_RTI:
        case OP_RES:
        default:
            running = 0;
            break;
        }
    }
    restore_input_buffering();
    return 0;
}
