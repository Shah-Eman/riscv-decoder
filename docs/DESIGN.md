# Design Notes — RV32I Instruction Decoder

## Module breakdown

| Module | Responsibility |
|--------|----------------|
| `memory.[ch]` | Simulated byte-addressed memory; loads a hex image little-endian; reconstructs 32-bit words. |
| `decoder.[ch]` | Pure decode logic: raw 32-bit word → `decoded_instr_t` (fields + immediate + assembly string). No I/O. |
| `main.c` | CLI parsing, orchestration, and formatted output. |
| `common.h` | Shared constants and the `EXTRACT_BITS` macro. |

Keeping decode logic free of I/O means the same `decode_instruction()` is
reused unchanged by both `main.c` and the unit tests.

## Why shift-and-mask instead of bit-field structs

The module shows both approaches. We chose explicit shift-and-mask
(`EXTRACT_BITS`) for the real decoder because C bit-field layout is
*implementation-defined* (order and padding vary by compiler/endianness).
Shift-and-mask is fully portable and matches how the hardware and the RISC-V
spec describe the fields (`instruction[6:0]`, etc.).

## Field extraction

Every instruction shares the same field positions, so `extract_fields()` pulls
`opcode/rd/funct3/rs1/rs2/funct7` once up front. The opcode then selects the
format, which determines how the immediate is assembled and which fields are
actually meaningful.

## Immediate reconstruction

Each format scrambles the immediate bits differently; each has its own helper:

| Format | Immediate bits | Width sign-extended from |
|--------|----------------|--------------------------|
| I | `inst[31:20]` | 12 |
| S | `inst[31:25]` , `inst[11:7]` | 12 |
| B | `inst[31]`,`inst[7]`,`inst[30:25]`,`inst[11:8]` (`<<1`) | 13 |
| U | `inst[31:12] << 12` | (no extension; low bits 0) |
| J | `inst[31]`,`inst[19:12]`,`inst[20]`,`inst[30:21]` (`<<1`) | 21 |

`sign_extend(val, bits)` uses the branchless trick
`(val ^ sign_bit) - sign_bit`: if the sign bit is set the subtraction fills the
upper bits with 1s, otherwise it is a no-op. B- and J-type immediates are
1-bit-shifted because branch/jump targets are 2-byte aligned (bit 0 is implicit).

## Enums

- `opcode_t` names each base opcode so the dispatch `switch` reads clearly.
- `alu_op_t` records the ALU operation implied by R-type / I-arith instructions
  (this is what a later execute stage would consume).
- `instr_format_t` records the decoded format and drives the valid/unknown count.

## Mnemonic selection

`funct3` (and `funct7` bit 30, i.e. `0x20`, for `sub`/`sra`/`srai`) select the
mnemonic via small lookup functions. Shift-immediates (`slli/srli/srai`) print
a 5-bit shift amount rather than a sign-extended immediate, per the spec.

## Robustness

`decode_instruction()` never fails: any opcode without a matching mnemonic gets
`format = FMT_UNKNOWN` and assembly `"UNKNOWN"`, so a corrupt or non-RV32I word
(e.g. `0xDEADBEEF` whose low 7 bits happen to be a valid opcode, or `0x0000000B`
whose opcode is unassigned) is handled gracefully instead of crashing.

## Memory safety

`memory_read_word()` and `memory_load_hex()` bounds-check every access against
the allocated size, and `main` always pairs `memory_init()` with
`memory_free()`. Verified with `make valgrind` (0 errors, 0 leaks).

## Testing strategy

- `make unittest` decodes ~14 known-good encodings (one per format family, plus
  a negative-offset branch and an unknown opcode) and string-compares the
  disassembly.
- `make test` runs the tool over all six hex programs for an end-to-end check.
