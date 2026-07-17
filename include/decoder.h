/*
 * decoder.h — RV32I instruction decoder types and API.
 */
#ifndef DECODER_H
#define DECODER_H

#include <stdint.h>

/* RV32I base opcodes (bits [6:0]). */
typedef enum {
    OP_LOAD   = 0x03,
    OP_I_TYPE = 0x13, /* immediate arithmetic (ADDI, etc.) */
    OP_AUIPC  = 0x17,
    OP_STORE  = 0x23,
    OP_R_TYPE = 0x33,
    OP_LUI    = 0x37,
    OP_BRANCH = 0x63,
    OP_JALR   = 0x67,
    OP_JAL    = 0x6F,
    OP_SYSTEM = 0x73,
} opcode_t;

/* ALU operation implied by an R-type / I-arith instruction. */
typedef enum {
    ALU_ADD, ALU_SUB, ALU_SLL, ALU_SLT, ALU_SLTU,
    ALU_XOR, ALU_SRL, ALU_SRA, ALU_OR, ALU_AND,
    ALU_NONE, /* instruction is not an ALU op */
} alu_op_t;

/* The instruction encoding format (determines how the immediate is built). */
typedef enum {
    FMT_R, FMT_I, FMT_S, FMT_B, FMT_U, FMT_J, FMT_UNKNOWN,
} instr_format_t;

/* Fully decoded instruction. `assembly` holds the human-readable disassembly. */
typedef struct {
    uint32_t       raw;
    uint32_t       opcode;
    uint32_t       rd;
    uint32_t       rs1;
    uint32_t       rs2;
    uint32_t       funct3;
    uint32_t       funct7;
    int32_t        imm;      /* sign-extended immediate (0 when N/A)  */
    alu_op_t       alu_op;
    instr_format_t format;
    char           assembly[64];
} decoded_instr_t;

/* Decode a raw 32-bit instruction word into `out`. Never fails: unrecognised
 * encodings get format FMT_UNKNOWN and assembly "UNKNOWN". */
void decode_instruction(uint32_t raw, decoded_instr_t *out);

#endif /* DECODER_H */
