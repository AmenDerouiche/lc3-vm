#include <stdio.h>
#include "lc3.h"

static int tests_failed = 0;

static void check(int condition, const char *name)
{
    if (condition)
    {
        printf("PASS  %s\n", name);
    }
    else
    {
        printf("FAIL  %s\n", name);
        tests_failed++;
    }
}

static void test_add_immediate(void)
{
    vm_reset();
    memory[0x3000] = 0x1261; /* ADD R1, R1, #1 */
    vm_step();
    check(reg[R_R1] == 1, "ADD imm: R1 = 1");
    check(reg[R_COND] == FL_POS, "ADD imm: flag POS");
    check(reg[R_PC] == 0x3001, "ADD imm: PC moved by 1");
}

static void test_add_negative(void)
{
    vm_reset();
    memory[0x3000] = 0x103F; /* ADD R0, R0, #-1 */
    vm_step();
    check(reg[R_R0] == 0xFFFF, "ADD neg: R0 = -1");
    check(reg[R_COND] == FL_NEG, "ADD neg: flag NEG");
}

static void test_add_register(void)
{
    vm_reset();    // 1. clean VM
    reg[R_R0] = 5; // 2. setup
    reg[R_R1] = 7;
    memory[0x3000] = 0x1401;                // 3. put the instruction at PC_START
    vm_step();                              // 4. run ONE instruction
    check(reg[R_R2] == 12, "ADD register"); // 5. check the result
}

static void test_and_clear_register(void)
{
    vm_reset();              // 1. clean VM
    reg[R_R0] = 0x1234;      // 2. setup
    memory[0x3000] = 0x5020; // 3. put the instruction at PC_START
    vm_step();               // 4. run ONE instruction
    check(reg[R_R0] == 0, "AND clear: value");
    check(reg[R_COND] == FL_ZRO, "AND clear: flag");
}

static void test_not_register(void)
{
    vm_reset();
    reg[R_R0] = 0x00FF;
    memory[0x3000] = 0x923F;
    vm_step();
    check(reg[R_R1] == 0xFF00 && reg[R_COND] == FL_NEG, "NOT and FLAG");
}

static void test_brz_taken(void)
{
    vm_reset();
    memory[0x3000] = 0x0402;
    vm_step();
    check(reg[R_PC] == 0x3003, "BRz taken");
}

static void test_brz_not_taken(void)
{
    vm_reset();
    reg[R_COND] = FL_POS;
    memory[0x3000] = 0x0402;
    vm_step();
    check(reg[R_PC] == 0x3001, "BRz not taken");
}

static void test_load(void)
{
    vm_reset();
    memory[0x3000] = 0x2001;
    memory[0x3002] = 42;
    vm_step();
    check(reg[R_R0] == 42, "LOAD");
}

static void test_store(void)
{
    vm_reset();
    reg[R_R0] = 99;
    memory[0x3000] = 0x3001;
    vm_step();
    check(memory[0x3002] == 99, "STORE");
}

static void test_load_effective_address(void)
{
    vm_reset();
    memory[0x3000] = 0xE002;
    vm_step();
    check(reg[R_R0] == 0x3003, "LOAD EFFECTIVE ADDRESS");
}

static void test_jump(void)
{
    vm_reset();
    reg[R_R2] = 0x4000;
    memory[0x3000] = 0xC080;
    vm_step();
    check(reg[R_PC] == 0x4000, "JUMP");
}

static void test_halt(void)
{
    vm_reset();
    memory[0x3000] = 0xF025;
    int r = vm_step();
    check(r == 0, "HALT");
}

int main(void)
{
    test_add_immediate();
    test_add_negative();
    test_add_register();
    test_and_clear_register();
    test_not_register();
    test_brz_taken();
    test_brz_not_taken();
    test_load();
    test_store();
    test_load_effective_address();
    test_jump();
    test_halt();

    printf("\n%d test(s) failed\n", tests_failed);
    return tests_failed != 0;
}