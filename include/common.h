/*
 * common.h — shared macros, constants, and types for the RISC-V decoder.
 */
#ifndef COMMON_H
#define COMMON_H

#include <stdint.h>
#include <stddef.h>

/* ---- Project-wide constants (no magic numbers scattered in the code) ---- */
#define NUM_REGISTERS 32u
#define MEMORY_SIZE   65536u   /* 64 KB of simulated instruction memory */
#define INSTR_BYTES   4u       /* every RV32 instruction is 4 bytes wide  */
#define OPCODE_MASK   0x7Fu    /* opcode lives in bits [6:0]              */

/*
 * Function-like macro: extract bits [high:low] (inclusive) from a 32-bit
 * value. Parenthesised everywhere to be safe against operator precedence.
 * Example: EXTRACT_BITS(instr, 6, 0) -> the 7-bit opcode field.
 */
#define EXTRACT_BITS(val, high, low) \
    (((val) >> (low)) & ((1U << ((high) - (low) + 1)) - 1))

#endif /* COMMON_H */
