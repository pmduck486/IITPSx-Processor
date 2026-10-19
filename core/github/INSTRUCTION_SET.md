# IITPSx Instruction Set

[Back to README](README.md)

Four 32-bit registers: **A** and **B** (an internal two-element stack), **PC**
and **SP**. Each instruction has either no operand or one signed 24-bit
operand. PC is incremented before every instruction executes.

## Instructions

| Mnemonic | Opcode | Operand | Meaning |
|---|---:|---|---|
| `ldc` | 0 | value | B := A; A := value |
| `adc` | 1 | value | A := A + value |
| `ldl` | 2 | offset | B := A; A := memory[SP + offset] |
| `stl` | 3 | offset | memory[SP + offset] := A; A := B |
| `ldnl` | 4 | offset | A := memory[A + offset] |
| `stnl` | 5 | offset | memory[A + offset] := B |
| `add` | 6 | - | A := B + A |
| `sub` | 7 | - | A := B - A |
| `shl` | 8 | - | A := B << A |
| `shr` | 9 | - | A := B >> A (arithmetic) |
| `adj` | 10 | value | SP := SP + value |
| `a2sp` | 11 | - | SP := A; A := B |
| `sp2a` | 12 | - | B := A; A := SP |
| `call` | 13 | offset | B := A; A := PC; PC := PC + offset |
| `return` | 14 | - | PC := A; A := B |
| `brz` | 15 | offset | if A == 0 then PC := PC + offset |
| `brlz` | 16 | offset | if A < 0 then PC := PC + offset |
| `br` | 17 | offset | PC := PC + offset |
| `HALT` | 18 | - | stop the emulator |
| `mul` | 19 | - | A := B * A |
| `div` | 20 | - | A := B / A (error if A == 0) |

Directives:

| Directive | Meaning |
|---|---|
| `data value` | reserve one word holding a 32-bit value |
| `label: SET value` | give the label a value instead of an address (no memory used) |

## Encoding

```
word = ((operand & 0xFFFFFF) << 8) | opcode
```

`data` stores its full 32-bit value instead.

## Assembly syntax

```asm
; a comment
label:              ; a label on its own
        ldc 5       ; an instruction
loop:   adc -1      ; a label and an instruction
        brz done    ; forward reference
        br loop
done:   HALT
size:   SET 10      ; constant
table:  data 0x1F   ; hex, octal (017) and signed (+5, -5) numbers
```

- Labels: a letter followed by letters or digits, up to 64 characters,
  case-sensitive.
- Mnemonics are not case-sensitive (`HALT` = `halt`).
- Numbers: decimal, hex (`0x`) or octal (leading `0`), with an optional sign,
  read as 32-bit two's complement.
- For `br`, `brz`, `brlz` and `call`, a label becomes the offset
  `target - (address + 1)`; a number is used as the offset itself.
