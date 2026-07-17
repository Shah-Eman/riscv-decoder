/*
 * memory.c — implementation of the simulated memory + hex loader.
 */
#include "memory.h"
#include "common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int memory_init(memory_t *mem, size_t size) {
    mem->data = calloc(size, 1); /* calloc zero-initialises, like RAM at reset */
    if (mem->data == NULL) {
        return -1;
    }
    mem->size = size;
    return 0;
}

void memory_free(memory_t *mem) {
    free(mem->data);
    mem->data = NULL;
    mem->size = 0;
}

int memory_load_hex(memory_t *mem, const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        perror("Cannot open hex file");
        return -1;
    }

    char line[64];
    uint32_t addr = 0;
    int count = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        /* Skip blank lines and comments so test files can be annotated. */
        if (line[0] == '\n' || line[0] == '\r' || line[0] == '#' ||
            (line[0] == '/' && line[1] == '/')) {
            continue;
        }

        char *end = NULL;
        uint32_t word = (uint32_t)strtoul(line, &end, 16);
        if (end == line) {
            continue; /* no hex digits parsed on this line */
        }

        if ((size_t)addr + 3 >= mem->size) {
            break; /* memory full */
        }

        /* Store little-endian: least-significant byte at the lowest address. */
        mem->data[addr + 0] = (uint8_t)((word >> 0) & 0xFF);
        mem->data[addr + 1] = (uint8_t)((word >> 8) & 0xFF);
        mem->data[addr + 2] = (uint8_t)((word >> 16) & 0xFF);
        mem->data[addr + 3] = (uint8_t)((word >> 24) & 0xFF);

        addr += INSTR_BYTES;
        count++;
    }

    fclose(fp);
    return count;
}

uint32_t memory_read_word(const memory_t *mem, uint32_t addr) {
    if ((size_t)addr + 3 >= mem->size) {
        return 0;
    }
    /* Reassemble the little-endian bytes into a 32-bit word. */
    return (uint32_t)mem->data[addr + 0] |
           ((uint32_t)mem->data[addr + 1] << 8) |
           ((uint32_t)mem->data[addr + 2] << 16) |
           ((uint32_t)mem->data[addr + 3] << 24);
}
