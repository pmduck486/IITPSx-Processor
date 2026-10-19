# Architecture

[Back to README](README.md)

## Overview

```mermaid
flowchart LR
    SRC["prog.asm"] --> ASM["asm.c<br/>two-pass assembler"]
    ASM --> OBJ["prog.o<br/>binary words"]
    ASM --> LST["prog.lst<br/>listing"]
    ASM --> LOG["prog.log<br/>messages + labels"]
    OBJ --> EMU["emu.c<br/>emulator"]
    EMU --> OUT["registers, trace,<br/>memory dump"]
```

The object file is the only link between the two programs: the emulator never
sees the assembly source.

---

## Assembler (`asm.c`)

### Two passes, one routine

`processFile(source, pass, listing)` reads the whole file and is called twice.

```mermaid
flowchart TD
    M["main"] --> P1["processFile(source, 1, NULL)<br/>PASS 1"]
    P1 --> P2["processFile(source, 2, listing)<br/>PASS 2"]
    P2 --> CW["checkWholeProgram<br/>unused labels, no HALT, empty"]
    CW --> SORT["qsort messages by line"]
    SORT --> D{"errors?"}
    D -- no --> O["writeObjectFile -> .o"]
    D -- yes --> R["remove old .o"]
    O --> L["writeLogFile -> .log"]
    R --> L
```

For every line, both passes run `readSourceLine` and `processLine`:

```mermaid
flowchart TD
    R["readSourceLine"] --> S["splitLine<br/>label / mnemonic / operand"]
    S --> F["findInstruction"]
    F --> Q{"pass?"}
    Q -- "1" --> DL["defineLabel<br/>(address of the line)"]
    Q -- "2" --> AS["assembleStatement<br/>check, encode, list"]
    DL --> N["locationCounter += 0 or 1"]
    AS --> N
    N --> R
```

| Pass | Does | Does not |
|---|---|---|
| 1 | assigns every line an address, builds the label table, handles `SET` | generate code, complain about undefined labels |
| 2 | checks every statement, evaluates operands, encodes words, writes the listing | define labels again |

Every statement takes exactly one word in **both** passes, even an invalid
one, so the two passes always agree on the addresses.

### Data structures

| Structure | Holds |
|---|---|
| `instructionTable[]` | mnemonic, opcode and operand type of the 21 instructions plus `data` and `SET` |
| `labelTable[]` | name, value, defining line, `SET` flag, used flag (up to 16384) |
| `messages[]` | every error and warning with its line (up to 10000), sorted at the end |
| `programWords[]` | the encoded words (up to 65536) |

### Encoding

```
 31                                   8 7            0
+--------------------------------------+--------------+
|      operand (24-bit two's complement)|    opcode    |
+--------------------------------------+--------------+

word = ((operand & 0xFFFFFF) << 8) | opcode
```

A label used by `br`, `brz`, `brlz` or `call` becomes the offset
`target - (address + 1)`, because PC already points at the next instruction
when a branch executes:

```
00000000 00000500  ldc 5
00000001 FFFFFF01  adc -1       ; loop
00000002 0000010F  brz done     ; offset 4 - (2 + 1) = 1
00000003 FFFFFD11  br loop      ; offset 1 - (3 + 1) = -3
00000004 00000012  HALT         ; done
```

### Object file

Raw 32-bit words, least significant byte first, no header, written in binary
mode. It is written only when there are no errors; an old one is deleted
otherwise, so a broken program cannot be run by mistake.

---

## Emulator (`emu.c`)

### Processor loop

```mermaid
flowchart TD
    L["loadObjectFile<br/>.o -> memory[0..]"] --> C1{"PC inside<br/>the program?"}
    C1 -- no --> E["runtime error"]
    C1 -- yes --> C2{"below the<br/>instruction limit?"}
    C2 -- no --> E
    C2 -- yes --> F["fetch: word = memory[PC]"]
    F --> D["decode: opcode = bits 7..0<br/>operand = bits 31..8, sign-extended"]
    D --> P["PC++"]
    P --> X["executeInstruction(opcode, operand)"]
    X -- "1: continue" --> C1
    X -- "0: HALT" --> H["print registers, dump, exit 0"]
    X -- "-1: error" --> E
    E --> EE["print cause, PC, word, registers, exit 1"]
```

### Machine state

| Item | Details |
|---|---|
| `A`, `B` | two-element register stack: `ldc` does `B := A; A := value` |
| `PC` | incremented **before** the instruction executes |
| `SP` | starts at `0xFF000` (near the top), the stack grows down |
| memory | 2^20 = 1,048,576 words of 32 bits |

### Memory map

```
0x00000  +-----------------------------+
         | program and data (from .o)  |
         |                             |
         |          free               |
         |                             |
0xFF000  +-----------------------------+  <- initial SP, stack grows down
         | 4095 words for SP + offset  |     (stl 1, ldl 3 ... work at once)
0xFFFFF  +-----------------------------+
```

A program that never sets `SP` still works. Programs can set their own stack
as usual with `ldc 0x1000` / `a2sp`.

### 32-bit arithmetic

Signed overflow is undefined behaviour in C, so `add`, `sub`, `mul` and `shl`
are computed on `unsigned long` and converted back with `toSigned32`. This
wraps exactly like 32-bit hardware. `shr` is an arithmetic shift (it keeps the
sign) and `div` rounds towards zero.

### Runtime errors

| Error | Detected by |
|---|---|
| division by zero | `div` with A = 0 |
| division overflow | `-2147483648 / -1` |
| invalid opcode | opcode above 20 (for example data executed as code) |
| memory outside 0..1048575 | `checkAddress` for `ldl`, `stl`, `ldnl`, `stnl` |
| PC outside the program | checked before every fetch (missing `HALT`, bad return) |
| shift amount outside 0..31 | `shl`, `shr` |
| endless loop | instruction limit (default 10,000,000) |
