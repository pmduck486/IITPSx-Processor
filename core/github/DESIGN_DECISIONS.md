# Design Decisions

[Back to README](README.md)

## Assembler

1. **One routine for both passes.** `processFile` is called with pass 1 and
   pass 2; the source file is simply read twice. This reuses the code and
   needs no internal copy of the program.
2. **Every statement takes one word in both passes,** even an invalid one, so
   both passes assign the same addresses.
3. **Branch offsets.** A label used by `br`, `brz`, `brlz` or `call` becomes
   `target - (address + 1)`, because PC is incremented before execution. A
   number on a branch is the offset itself. Other operands use the label's
   value directly (`ldc table` loads the address of `table`).
4. **Numbers** are read with `strtoul` (base 0: decimal, `0x` hex, leading-0
   octal) as 32-bit two's complement values. A number is valid only if the
   whole token is converted, so `08ge` is rejected.
5. **Operand range.** Instruction operands must fit in 24 bits
   (-8388608 .. 8388607); `data` keeps all 32 bits.
6. **Case.** Labels are case-sensitive; mnemonics are not.
7. **`SET`** takes a number and uses no memory.
8. **Messages** are stored, sorted by line (with a sequence number to keep
   the order stable) and printed at the end to the listing, the screen and
   the log.
9. **No object file on errors,** and an existing one is removed.
10. **Object file format:** raw 32-bit words, least significant byte first,
    no header, written in binary mode.
11. **Exit code 1** also when the `.o` or `.log` cannot be written, so a
    missing output file is always noticed.
12. **Fixed-size tables** with checked limits (16384 labels, 10000 messages,
    65536 words, 512-character lines) and a simple linear label search.

## Emulator

13. **PC is incremented before execution,** as the specification says. This
    is why branch offsets are counted from the next instruction.
14. **Unsigned arithmetic** avoids undefined behaviour in C and wraps like
    32-bit hardware. `shr` is arithmetic; `div` rounds towards zero.
15. **Every runtime error stops the program** with the cause, the PC, the
    instruction and the registers. Running past the loaded program is an
    error, which catches a missing `HALT` or a bad return immediately.
16. **Instruction limit** (default 10,000,000, `-limit N`), because an endless
    loop cannot be detected in general.
17. **Initial SP = 0xFF000** (1048576 - 4096). The stack grows down from near
    the top of memory, far from the program, so a program that never sets SP
    still runs. The 4095 words above SP leave room for locals at positive
    offsets such as `stl 1`.
18. **Empty programs** produce a warning; the emulator refuses an empty
    object file.
