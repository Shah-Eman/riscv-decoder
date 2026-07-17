/*
 * decoder.c — RV32I instruction decode logic.
 *
 * Strategy: pull the common fields with shift-and-mask (portable, unlike
 * bit-fields), build the correctly-shaped immediate per format, look up the
 * mnemonic from funct3/funct7 tables, then render the assembly string.
 */
#include "decoder.h"
#include "common.h"

#include <stdio.h>

/* ---- immediate reconstruction helpers ---- */

/* Sign-extend the low `bits` bits of `val` to a full 32-bit signed integer. */
static int32_t sign_extend(uint32_t val, int bits) {
    uint32_t sign_bit = 1U << (bits - 1);
    return (int32_t)((val ^ sign_bit) - sign_bit);
}

static int32_t imm_i(uint32_t r) {
    return sign_extend(EXTRACT_BITS(r, 31, 20), 12);
}

static int32_t imm_s(uint32_t r) {
    uint32_t imm = (EXTRACT_BITS(r, 31, 25) << 5) | EXTRACT_BITS(r, 11, 7);
    return sign_extend(imm, 12);
}

static int32_t imm_b(uint32_t r) {
    /* imm[12|10:5|4:1|11], bit 0 is always 0 (2-byte aligned targets). */
    uint32_t imm = (EXTRACT_BITS(r, 31, 31) << 12) |
                   (EXTRACT_BITS(r, 7, 7)   << 11) |
                   (EXTRACT_BITS(r, 30, 25) << 5)  |
                   (EXTRACT_BITS(r, 11, 8)  << 1);
    return sign_extend(imm, 13);
}

static int32_t imm_u(uint32_t r) {
    /* Upper 20 bits already sit in place; low 12 bits are zero. */
    return (int32_t)(r & 0xFFFFF000u);
}

static int32_t imm_j(uint32_t r) {
    /* imm[20|10:1|11|19:12], bit 0 always 0. */
    uint32_t imm = (EXTRACT_BITS(r, 31, 31) << 20) |
                   (EXTRACT_BITS(r, 19, 12) << 12) |
                   (EXTRACT_BITS(r, 20, 20) << 11) |
                   (EXTRACT_BITS(r, 30, 21) << 1);
    return sign_extend(imm, 21);
}

/* ---- mnemonic lookup tables ---- */

static const char *r_type_name(uint32_t f3, uint32_t f7) {
    switch (f3) {
        case 0x0: return (f7 == 0x20) ? "sub" : "add";
        case 0x1: return "sll";
        case 0x2: return "slt";
        case 0x3: return "sltu";
        case 0x4: return "xor";
        case 0x5: return (f7 == 0x20) ? "sra" : "srl";
        case 0x6: return "or";
        case 0x7: return "and";
        default:  return NULL;
    }
}

static const char *i_arith_name(uint32_t f3, uint32_t f7) {
    switch (f3) {
        case 0x0: return "addi";
        case 0x1: return "slli";
        case 0x2: return "slti";
        case 0x3: return "sltiu";
        case 0x4: return "xori";
        case 0x5: return (f7 == 0x20) ? "srai" : "srli";
        case 0x6: return "ori";
        case 0x7: return "andi";
        default:  return NULL;
    }
}

static const char *load_name(uint32_t f3) {
    switch (f3) {
        case 0x0: return "lb";
        case 0x1: return "lh";
        case 0x2: return "lw";
        case 0x4: return "lbu";
        case 0x5: return "lhu";
        default:  return NULL;
    }
}

static const char *store_name(uint32_t f3) {
    switch (f3) {
        case 0x0: return "sb";
        case 0x1: return "sh";
        case 0x2: return "sw";
        default:  return NULL;
    }
}

static const char *branch_name(uint32_t f3) {
    switch (f3) {
        case 0x0: return "beq";
        case 0x1: return "bne";
        case 0x4: return "blt";
        case 0x5: return "bge";
        case 0x6: return "bltu";
        case 0x7: return "bgeu";
        default:  return NULL;
    }
}

/* Map an R-type/I-arith funct3+funct7 to the ALU op enum (satisfies the
 * "use enums for ALU operations" requirement and documents intent). */
static alu_op_t alu_op_of(uint32_t f3, uint32_t f7) {
    switch (f3) {
        case 0x0: return (f7 == 0x20) ? ALU_SUB : ALU_ADD;
        case 0x1: return ALU_SLL;
        case 0x2: return ALU_SLT;
        case 0x3: return ALU_SLTU;
        case 0x4: return ALU_XOR;
        case 0x5: return (f7 == 0x20) ? ALU_SRA : ALU_SRL;
        case 0x6: return ALU_OR;
        case 0x7: return ALU_AND;
        default:  return ALU_NONE;
    }
}

/* ---- common field extraction ---- */

static void extract_fields(uint32_t raw, decoded_instr_t *d) {
    d->raw    = raw;
    d->opcode = EXTRACT_BITS(raw, 6, 0);
    d->rd     = EXTRACT_BITS(raw, 11, 7);
    d->funct3 = EXTRACT_BITS(raw, 14, 12);
    d->rs1    = EXTRACT_BITS(raw, 19, 15);
    d->rs2    = EXTRACT_BITS(raw, 24, 20);
    d->funct7 = EXTRACT_BITS(raw, 31, 25);
    d->imm    = 0;
    d->alu_op = ALU_NONE;
    d->format = FMT_UNKNOWN;
}

/* ---- top-level decode ---- */

void decode_instruction(uint32_t raw, decoded_instr_t *d) {
    extract_fields(raw, d);
    const char *name = NULL;

    switch (d->opcode) {
        case OP_R_TYPE:
            d->format = FMT_R;
            d->alu_op = alu_op_of(d->funct3, d->funct7);
            name = r_type_name(d->funct3, d->funct7);
            if (name) {
                snprintf(d->assembly, sizeof(d->assembly),
                         "%s x%u, x%u, x%u", name, d->rd, d->rs1, d->rs2);
            }
            break;

        case OP_I_TYPE:
            d->format = FMT_I;
            d->imm = imm_i(raw);
            d->alu_op = alu_op_of(d->funct3, EXTRACT_BITS(raw, 31, 25));
            name = i_arith_name(d->funct3, EXTRACT_BITS(raw, 31, 25));
            if (name) {
                if (d->funct3 == 0x1 || d->funct3 == 0x5) {
                    /* shifts use a 5-bit shift amount, not a signed immediate */
                    snprintf(d->assembly, sizeof(d->assembly),
                             "%s x%u, x%u, %u", name, d->rd, d->rs1,
                             EXTRACT_BITS(raw, 24, 20));
                } else {
                    snprintf(d->assembly, sizeof(d->assembly),
                             "%s x%u, x%u, %d", name, d->rd, d->rs1, d->imm);
                }
            }
            break;

        case OP_LOAD:
            d->format = FMT_I;
            d->imm = imm_i(raw);
            name = load_name(d->funct3);
            if (name) {
                snprintf(d->assembly, sizeof(d->assembly),
                         "%s x%u, %d(x%u)", name, d->rd, d->imm, d->rs1);
            }
            break;

        case OP_STORE:
            d->format = FMT_S;
            d->imm = imm_s(raw);
            name = store_name(d->funct3);
            if (name) {
                snprintf(d->assembly, sizeof(d->assembly),
                         "%s x%u, %d(x%u)", name, d->rs2, d->imm, d->rs1);
            }
            break;

        case OP_BRANCH:
            d->format = FMT_B;
            d->imm = imm_b(raw);
            name = branch_name(d->funct3);
            if (name) {
                snprintf(d->assembly, sizeof(d->assembly),
                         "%s x%u, x%u, %d", name, d->rs1, d->rs2, d->imm);
            }
            break;

        case OP_LUI:
            d->format = FMT_U;
            d->imm = imm_u(raw);
            name = "lui";
            snprintf(d->assembly, sizeof(d->assembly),
                     "lui x%u, 0x%X", d->rd, (uint32_t)d->imm >> 12);
            break;

        case OP_AUIPC:
            d->format = FMT_U;
            d->imm = imm_u(raw);
            name = "auipc";
            snprintf(d->assembly, sizeof(d->assembly),
                     "auipc x%u, 0x%X", d->rd, (uint32_t)d->imm >> 12);
            break;

        case OP_JAL:
            d->format = FMT_J;
            d->imm = imm_j(raw);
            name = "jal";
            snprintf(d->assembly, sizeof(d->assembly),
                     "jal x%u, %d", d->rd, d->imm);
            break;

        case OP_JALR:
            d->format = FMT_I;
            d->imm = imm_i(raw);
            name = "jalr";
            snprintf(d->assembly, sizeof(d->assembly),
                     "jalr x%u, %d(x%u)", d->rd, d->imm, d->rs1);
            break;

        default:
            name = NULL;
            break;
    }

    if (name == NULL) {
        d->format = FMT_UNKNOWN;
        snprintf(d->assembly, sizeof(d->assembly), "UNKNOWN");
    }
}
