/*
 * main.c — entry point: parse the CLI, load a hex image, decode every
 * instruction, and print the disassembly.
 */
#include <stdio.h>
#include <stdlib.h>

#include "common.h"
#include "memory.h"
#include "decoder.h"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <hex_file>\n", argv[0]);
        return EXIT_FAILURE;
    }
    const char *hex_file = argv[1];

    memory_t mem;
    if (memory_init(&mem, MEMORY_SIZE) != 0) {
        fprintf(stderr, "Failed to allocate %u bytes of memory\n", MEMORY_SIZE);
        return EXIT_FAILURE;
    }

    int count = memory_load_hex(&mem, hex_file);
    if (count < 0) {
        memory_free(&mem);
        return EXIT_FAILURE;
    }

    printf("RISC-V RV32I Instruction Decoder\n");
    printf("================================\n");
    printf("Loaded %d instructions from %s\n", count, hex_file);
    printf("%-10s %-10s %s\n", "Addr", "Hex", "Assembly");
    printf("---------- ---------- -------------------------\n");

    int valid = 0;
    int unknown = 0;
    for (int i = 0; i < count; i++) {
        uint32_t addr = (uint32_t)i * INSTR_BYTES;
        uint32_t raw = memory_read_word(&mem, addr);

        decoded_instr_t d;
        decode_instruction(raw, &d);

        printf("0x%08X %08X %s\n", addr, raw, d.assembly);

        if (d.format == FMT_UNKNOWN) {
            unknown++;
        } else {
            valid++;
        }
    }

    printf("Decoded %d instructions (%d valid, %d unknown)\n",
           count, valid, unknown);

    memory_free(&mem);
    return EXIT_SUCCESS;
}
