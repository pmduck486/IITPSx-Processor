# Tests

[Back to README](README.md)

Every test program states its expected results at the top, for example:

```asm
; EXPECTED RESULT: halts
; EXPECTED RESULT: A = 21
; EXPECTED RESULT: mem result = 1 10 45 120 210 252 210 120 45 10
```

| Kind | Checks |
|---|---|
| `assembles` | asm exits with 0 |
| `assembly-error N` | asm exits with 1 and reports exactly N errors |
| `asm-message text` | the assembler printed this message |
| `halts` | emu reached `HALT` (exit 0) |
| `runtime-error text` | emu stopped with this error (exit 1) |
| `A = n`, `B = n` | final register value |
| `mem label = n1 n2 ...` | memory words from the label's address onwards |

Each test folder also holds the listing (`.lst`), the log with the emulator
output and memory dump (`.log`) and the object file (`.o`). The overall result
is in [`../tests/summary.txt`](../tests/summary.txt): **22 passed, 0 failed**.

## Test programs

### `tests/given/`: specification examples and the supplied program

| Test | Checks | Expected result |
|---|---|---|
| test01 | specification test1: valid but nonsense program | warnings only; endless loop stopped by the limit |
| test02 | specification test2: error handling | 9 errors, no object file |
| test03 | specification test3: `SET` with a forward reference | A = 141 |
| test04 | specification test4: `mul` and `div` | A = 21, B = 42 |
| test05 | supplied recursive binomial program | C(10,k) for k = 0..9 |

### `tests/algorithms/`

| Test | Algorithm | Expected result |
|---|---|---|
| test06 | sum of n numbers | 73 |
| test07 | polynomial 2x^3 - 3x^2 + 4x - 5 at x = 3 (Horner) | 34 |
| test08 | mean, variance and standard deviation | 5, 4, 2 |
| test09 | median (bubble sort, then the middle element) | 9 |
| test10 | factorial, iterative and recursive (without setting SP) | 120, 720 |
| test11 | gcd(1071, 462) by Euclid | 21 |
| test12 | binary search, found and not found | 5, -1 |

### `tests/edge_cases/`

| Test | Checks | Expected result |
|---|---|---|
| test13 | shifts, division towards zero, 32-bit wrap, largest 24-bit constant | 48 -4 -3 -727379968 16777214 -8 |
| test14 | `SET`, octal / signed / negative hex numbers, mixed case, labels | 14 255 -7 23 -16 |
| test15 | `a2sp`, `sp2a`, `adj`, `stl`/`ldl`, numeric branch offsets, `brlz` | 4094 99 99 4096 5 7 -1 |

### `tests/assembler_errors/`

| Test | Checks | Expected result |
|---|---|---|
| test16 | every kind of assembly error in one file | 28 errors, no object file |

### `tests/runtime_errors/`

| Test | Bug in the program | Expected error |
|---|---|---|
| test17 | mean of an empty list | division by zero |
| test18 | -2147483648 / -1 | division overflow |
| test19 | missing `HALT`, data executed as code | invalid opcode 153 |
| test20 | array index before the start of a table | memory access at address -16 |
| test21 | return address overwritten | PC = 0x64 outside the program |

### `bubble.asm`

A reusable `sort` procedure (array address in A, count on the stack, locals in
a stack frame), called for two arrays:

```
23 -4 7 0 15 7 -12 100 3 1  ->  -12 -4 0 1 3 7 7 15 23 100
5 4 3 2 1                   ->  1 2 3 4 5
```
