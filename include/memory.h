/*
 * memory.h — simulated byte-addressed memory and hex-image loading.
 */
#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>
#include <stddef.h>

/* A flat, byte-addressed memory region (like a RISC-V SoC's instruction RAM). */
typedef struct {
    uint8_t *data;
    size_t   size;
} memory_t;

/* Allocate `size` zero-initialised bytes. Returns 0 on success, -1 on failure. */
int memory_init(memory_t *mem, size_t size);

/* Release the backing buffer and reset the struct. Safe to call once. */
void memory_free(memory_t *mem);

/*
 * Load a text hex image: one 32-bit hex word per line, stored little-endian
 * (RISC-V convention). Blank lines and lines starting with '#' or '//' are
 * skipped. Returns the number of instructions (words) loaded, or -1 on error.
 */
int memory_load_hex(memory_t *mem, const char *filename);

/* Read a 32-bit little-endian word at byte address `addr`. Returns 0 if the
 * access would fall outside the allocated memory. */
uint32_t memory_read_word(const memory_t *mem, uint32_t addr);

#endif /* MEMORY_H */
