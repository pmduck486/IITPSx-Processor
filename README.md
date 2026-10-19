# IITPSx Assembler and Emulator

A **two-pass assembler** and an **emulator** for the IITPSx processor, written in
ISO C89, with a bubble sort program and 21 self-checking test programs.

CS2102 Digital Logic and Computer Organization, IIT Patna (2026).  
Author: **Pinakpani Mandal** (2501CS56)

```
prog.asm --> [ asm ] --> prog.o  --> [ emu ] --> registers, memory dump, trace
                     \-> prog.lst  (listing)
                     \-> prog.log  (errors, warnings, label table)
```

---

## Contents

| Document | What it explains |
|---|---|
| [ARCHITECTURE.md](core/github/ARCHITECTURE.md) | How the assembler and the emulator work, with Mermaid diagrams |
| [INSTRUCTION_SET.md](core/github/INSTRUCTION_SET.md) | The IITPSx instructions, encoding and assembly syntax |
| [TESTS.md](core/github/TESTS.md) | Every test program, what it checks and its expected result |
| [DESIGN_DECISIONS.md](core/github/DESIGN_DECISIONS.md) | The choices made in the design, and why |

---

## Quick start

```bash
# Navigate to the core directory
cd core

# Compile assembler and emulator with strict C89 flags
gcc -std=c89 -pedantic -W -Wall -Wpointer-arith -Wwrite-strings -Wstrict-prototypes asm.c -o asm
gcc -std=c89 -pedantic -W -Wall -Wpointer-arith -Wwrite-strings -Wstrict-prototypes emu.c -o emu
```

Both compile with **no warnings**. Plain `gcc asm.c -o asm` works too.

```bash
./asm tests/given/test04.asm          # writes test04.o, test04.lst, test04.log
./emu -after tests/given/test04.o     # runs it and prints registers and memory
```

```
Program halted normally after 6 instruction(s).
A  = 00000015 (21)
B  = 0000002A (42)
```

### Emulator options

| Option | Effect |
|---|---|
| `-trace` | print every instruction with A, B, SP and any memory write |
| `-before` | memory dump before execution |
| `-after` | memory dump after execution (also after a runtime error) |
| `-limit N` | stop after N instructions (default 10,000,000) |
| `-isa` | print the instruction set |

### Exit codes

| Program | 0 | 1 | 2 |
|---|---|---|---|
| `asm` | `.o` and `.log` written | assembly errors, or an output file could not be written | usage or source file error |
| `emu` | `HALT` reached | runtime error | usage or object file error |

---

## Features

**Assembler (`asm.c`)**
- One routine (`processFile`) performs both passes over the source
- Labels, forward references, `data`, `SET`, decimal / hex / octal numbers
- Branch labels converted to PC-relative offsets
- Errors with file and line: duplicate / undefined / invalid labels, unknown
  mnemonics, missing / unexpected / invalid operands, 24-bit and 32-bit range
  checks, over-long lines, table limits
- Warnings: unused label, branch to itself, missing `HALT`, empty program
- Listing with machine words, label lines, branch targets by name and the
  label table
- No object file is written when there are errors

**Emulator (`emu.c`)**
- Fetch, decode, increment PC, execute, as in the specification
- 32-bit arithmetic without undefined behaviour in C (done on unsigned values)
- Runtime errors: division by zero, division overflow, invalid opcode, memory
  access outside memory, PC outside the program, invalid shift amount,
  instruction limit
- Instruction trace and memory dumps

---

## Repository layout

```
core/
  asm.c                 assembler
  emu.c                 emulator
  bubble.asm            bubble sort (with .lst, .log, .o)
  claims                claims against the marking scheme
  tests/
    given/              test01-05   specification examples and the supplied program
    algorithms/         test06-12   sum, polynomial, statistics, median, factorial,
                                    gcd, binary search
    edge_cases/         test13-15   arithmetic limits, SET and number formats,
                                    stack and branches
    assembler_errors/   test16      every kind of assembly error
    runtime_errors/     test17-21   one program per runtime error
    summary.txt         result of every test: 22 passed, 0 failed
  github/               detailed technical documentation
```

Each `testNN.asm` states its expected results in `; EXPECTED RESULT:` lines,
next to its listing (`.lst`), log with the emulator output (`.log`) and object
file (`.o`).

---

## Results

- **22 of 22** programs (21 tests and bubble sort) give their expected results.
- For the supplied reference programs, the object files are **byte-for-byte
  identical** to the supplied ones.
- Both programs compile with `gcc -std=c89 -pedantic` and the full warning set
  without a single warning.
