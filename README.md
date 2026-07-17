# RISC-V RV32I Instruction Decoder

A command-line tool that reads a hex file of RISC-V RV32I machine code, decodes
each 32-bit instruction, and prints the human-readable assembly. This is the
front-end of a CPU simulator (MEDS Module 2 Grand Assignment).

## Features

- Decodes all RV32I instruction formats:
  - **R-type**: `add sub and or xor sll srl sra slt sltu`
  - **I-type (arith)**: `addi andi ori xori slti sltiu slli srli srai`
  - **I-type (load)**: `lb lh lw lbu lhu`
  - **S-type (store)**: `sb sh sw`
  - **B-type (branch)**: `beq bne blt bge bltu bgeu`
  - **U-type**: `lui auipc`
  - **J-type**: `jal`
  - **I-type (jump)**: `jalr`
- All immediates are correctly **sign-extended**.
- Unknown/unassigned opcodes print `UNKNOWN` instead of crashing.
- Loads memory images little-endian, exactly like an RTL `$readmemh`.

## Build

```bash
make            # build -> bin/riscv-decoder
make debug      # build with -DDEBUG -O0
make release    # build with -O2 -DNDEBUG
make clean      # remove build/ and bin/
```

Compiler flags: `gcc -Wall -Wextra -std=c11 -g`.

## Usage

```bash
./bin/riscv-decoder <hex_file>
```

A hex file is one 32-bit instruction word per line (blank lines and `#` / `//`
comments are ignored):

```
00500113
00A00193
003100B3
```

## Example

```
$ ./bin/riscv-decoder test/programs/mixed.hex
RISC-V RV32I Instruction Decoder
================================
Loaded 8 instructions from test/programs/mixed.hex
Addr       Hex        Assembly
---------- ---------- -------------------------
0x00000000 00500113 addi x2, x0, 5
0x00000004 00A00193 addi x3, x0, 10
0x00000008 003100B3 add x1, x2, x3
0x0000000C 40310133 sub x2, x2, x3
0x00000010 0020A023 sw x2, 0(x1)
0x00000014 0000A103 lw x2, 0(x1)
0x00000018 FE209CE3 bne x1, x2, -8
0x0000001C 004000EF jal x1, 4
Decoded 8 instructions (8 valid, 0 unknown)
```

## Testing

```bash
make test       # run the decoder against every file in test/programs/
make unittest   # run the decoder unit tests (test/test_decoder.c)
make valgrind   # run under Valgrind to confirm zero memory leaks
```

Test programs live in `test/programs/`: `r_type.hex`, `i_type.hex`,
`store.hex`, `branch.hex`, `jumps.hex`, and `mixed.hex`.

## Project layout

```
riscv-decoder/
├── include/   common.h, decoder.h, memory.h
├── src/       main.c, decoder.c, memory.c
├── test/      test_decoder.c + programs/*.hex
├── docs/      DESIGN.md
├── Makefile
└── README.md
```

See `docs/DESIGN.md` for the decoder's internal design and rationale.
