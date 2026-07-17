/*
 * test_decoder.c — unit tests for the instruction decoder. Build/run with:
 *   make unittest
 * Each case decodes a known-good encoding and checks the disassembly string.
 */
#include "decoder.h"

#include <stdio.h>
#include <string.h>

static int tests_run = 0;
static int tests_failed = 0;

static void check(uint32_t raw, const char *expected) {
    decoded_instr_t d;
    decode_instruction(raw, &d);
    tests_run++;

    int ok = (strcmp(d.assembly, expected) == 0);
    printf("0x%08X -> %-22s %s\n", raw, d.assembly, ok ? "OK" : "FAIL");
    if (!ok) {
        printf("    expected: '%s'\n", expected);
        tests_failed++;
    }
}

int main(void) {
    /* R-type */
    check(0x003100B3, "add x1, x2, x3");
    check(0x40310133, "sub x2, x2, x3");
    check(0x007372B3, "and x5, x6, x7");

    /* I-type arithmetic */
    check(0x00500113, "addi x2, x0, 5");
    check(0x0FF1F193, "andi x3, x3, 255");

    /* I-type load */
    check(0x0000A103, "lw x2, 0(x1)");

    /* S-type store */
    check(0x0020A023, "sw x2, 0(x1)");
    check(0x00309223, "sh x3, 4(x1)");

    /* B-type branch (incl. negative offset sign-extension) */
    check(0x00108063, "beq x1, x1, 0");
    check(0xFE209CE3, "bne x1, x2, -8");

    /* U-type / J-type / JALR */
    check(0x123450B7, "lui x1, 0x12345");
    check(0x004000EF, "jal x1, 4");
    check(0x000100E7, "jalr x1, 0(x2)");

    /* Unknown opcode must not crash */
    check(0x0000000B, "UNKNOWN");

    printf("\n%d tests run, %d failed.\n", tests_run, tests_failed);
    return (tests_failed == 0) ? 0 : 1;
}
