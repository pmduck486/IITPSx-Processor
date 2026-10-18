/*
 * EMU.C - EMULATOR FOR THE IITPSX PROCESSOR
 *
 * AUTHOR : PINAKPANI MANDAL
 * ROLL NO: 2501CS56
 * COURSE : CS2102, IIT PATNA
 *
 * DECLARATION: I DECLARE THAT THIS PROGRAM IS MY OWN WORK, WRITTEN FOR
 * THE CS2102 MINI PROJECT, AND THAT I CAN EXPLAIN EVERY PART OF IT.
 *
 * BUILD: gcc -std=c89 -pedantic -W -Wall -Wpointer-arith -Wwrite-strings
 *            -Wstrict-prototypes emu.c -o emu
 * USAGE: emu [-trace] [-before] [-after] [-limit N] [-isa] prog.o
 *
 * LOADS prog.o AT ADDRESS 0, THEN: FETCH, DECODE, PROGRAM COUNTER++,
 * EXECUTE, UNTIL HALT OR A RUNTIME ERROR.
 * MATH IS DONE UNSIGNED AND TURNED BACK WITH toSigned32(), SO IT WRAPS
 * LIKE 32 BIT HARDWARE (NO SIGNED OVERFLOW IN C).
 */

#include <stdio.h>     
#include <stdlib.h>    
#include <string.h>     
#include <stdarg.h>     /* va_list, ... : printf-style runtimeError() */

#define MEMORY_SIZE               1048576L  /* 2^20 words */
#define DEFAULT_INSTRUCTION_LIMIT 10000000L /* stops endless loops */
#define WORD_MASK                 0xFFFFFFFFUL
#define DUMP_WORDS_PER_ROW        4

/* ---- instruction set, index = opcode ---- */

typedef enum {
    OPERAND_NONE,
    OPERAND_VALUE,
    OPERAND_OFFSET      /* branch */
} OperandType;

typedef struct {
    const char *mnemonic;
    OperandType operandType;
    const char *meaning;
} OpcodeInfo;

enum {
    OP_LDC, OP_ADC, OP_LDL, OP_STL, OP_LDNL, OP_STNL, OP_ADD, OP_SUB,
    OP_SHL, OP_SHR, OP_ADJ, OP_A2SP, OP_SP2A, OP_CALL, OP_RETURN, OP_BRZ,
    OP_BRLZ, OP_BR, OP_HALT, OP_MUL, OP_DIV, OPCODE_COUNT
};

static const OpcodeInfo opcodeTable[OPCODE_COUNT] = {
    { "ldc",    OPERAND_VALUE,  "B := A; A := value"                     },
    { "adc",    OPERAND_VALUE,  "A := A + value"                         },
    { "ldl",    OPERAND_VALUE,  "B := A; A := memory[SP + offset]"       },
    { "stl",    OPERAND_VALUE,  "memory[SP + offset] := A; A := B"       },
    { "ldnl",   OPERAND_VALUE,  "A := memory[A + offset]"                },
    { "stnl",   OPERAND_VALUE,  "memory[A + offset] := B"                },
    { "add",    OPERAND_NONE,   "A := B + A"                             },
    { "sub",    OPERAND_NONE,   "A := B - A"                             },
    { "shl",    OPERAND_NONE,   "A := B << A"                            },
    { "shr",    OPERAND_NONE,   "A := B >> A (arithmetic)"               },
    { "adj",    OPERAND_VALUE,  "SP := SP + value"                       },
    { "a2sp",   OPERAND_NONE,   "SP := A; A := B"                        },
    { "sp2a",   OPERAND_NONE,   "B := A; A := SP"                        },
    { "call",   OPERAND_OFFSET, "B := A; A := PC; PC := PC + offset"     },
    { "return", OPERAND_NONE,   "PC := A; A := B"                        },
    { "brz",    OPERAND_OFFSET, "if A == 0 then PC := PC + offset"       },
    { "brlz",   OPERAND_OFFSET, "if A < 0 then PC := PC + offset"        },
    { "br",     OPERAND_OFFSET, "PC := PC + offset"                      },
    { "HALT",   OPERAND_NONE,   "stop the emulator"                      },
    { "mul",    OPERAND_NONE,   "A := B * A"                             },
    { "div",    OPERAND_NONE,   "A := B / A (error if A == 0)"           }
};

/* ---- machine state ---- */

static long memory[MEMORY_SIZE];
static long programSize = 0;
static long highestWritten = -1;    /* for the dump */

static long regA  = 0;
static long regB  = 0;
static long regPC = 0;
static long regSP = MEMORY_SIZE - 4096;   /* near the top, room for stl 1 */

static long instructionCount = 0;

/* last memory write, for -trace (-1 = none) */
static long lastWriteAddress = -1;
static long lastWriteValue   = 0;

/* runtime error details */
static char          errorText[256];
static long          errorPC        = 0;
static unsigned long errorWord      = 0;
static int           errorHasWord   = 0;    /* 0 if PC was outside */

/* ---- 32 bit arithmetic ---- */

/* low 32 bits of x as a signed number */
static long toSigned32(unsigned long x)
{
    x &= WORD_MASK;
    if (x & 0x80000000UL) {
        return -(long)((~x) & 0x7FFFFFFFUL) - 1L;
    }
    return (long)x;
}

static long add32(long x, long y)
{
    return toSigned32((unsigned long)x + (unsigned long)y);
}

static long subtract32(long x, long y)
{
    return toSigned32((unsigned long)x - (unsigned long)y);
}

static long multiply32(long x, long y)
{
    /* only the low 32 bits are kept */
    return toSigned32(((unsigned long)x & WORD_MASK) *
                      ((unsigned long)y & WORD_MASK));
}

/* amount is already checked to be 0..31 */
static long shiftLeft32(long value, long amount)
{
    return toSigned32(((unsigned long)value & WORD_MASK) << amount);
}

/* arithmetic shift, keeps the sign: -8 >> 1 = -4 */
static long shiftRight32(long value, long amount)
{
    if (value < 0) {
        return ~(~value >> amount);
    }
    return value >> amount;
}

/* ---- decoding ---- */

/* bits 31..8, sign extended from 24 bits */
static long decodeOperand(unsigned long word)
{
    long operand = (long)((word >> 8) & 0xFFFFFFUL);

    if (operand & 0x800000L) {
        operand -= 0x1000000L;
    }
    return operand;
}

/* word -> text like "br -1 (to 00000003)", text needs 64 chars */
static void disassemble(unsigned long word, long address, char *text)
{
    int opcode = (int)(word & 0xFF);
    long operand = decodeOperand(word);

    if (opcode >= OPCODE_COUNT) {
        sprintf(text, "??? (invalid opcode %d)", opcode);
    } else if (opcodeTable[opcode].operandType == OPERAND_NONE) {
        sprintf(text, "%s", opcodeTable[opcode].mnemonic);
    } else if (opcodeTable[opcode].operandType == OPERAND_VALUE) {
        sprintf(text, "%s %ld", opcodeTable[opcode].mnemonic, operand);
    } else {
        sprintf(text, "%s %ld (to %08lX)", opcodeTable[opcode].mnemonic,
                operand, (unsigned long)(address + 1 + operand) & WORD_MASK);
    }
}

/* ---- memory ---- */

/* save the error message, main prints it */
static void runtimeError(const char *format, ...)
{
    va_list arguments;

    va_start(arguments, format);
    vsprintf(errorText, format, arguments);
    va_end(arguments);
}

static int isValidAddress(long address)
{
    return address >= 0 && address < MEMORY_SIZE;
}

/* for ldl/stl/ldnl/stnl. returns 0 if outside memory */
static int checkAddress(long address, const char *instruction)
{
    if (!isValidAddress(address)) {
        runtimeError("%s accesses address %ld (0x%08lX), outside memory "
                     "0..%ld", instruction, address,
                     (unsigned long)address & WORD_MASK, MEMORY_SIZE - 1);
        return 0;
    }
    return 1;
}

static void storeWord(long address, long value)
{
    memory[address] = value;
    if (address > highestWritten) {
        highestWritten = address;
    }
    lastWriteAddress = address;
    lastWriteValue = value;
}

/* read prog.o into memory. returns 0 (and says why) if it fails */
static int loadObjectFile(const char *fileName)
{
    FILE *object;
    int bytes[4];
    int count;
    unsigned long word;

    object = fopen(fileName, "rb");
    if (object == NULL) {
        fprintf(stderr, "Cannot open object file '%s'\n", fileName);
        return 0;
    }

    for (;;) {
        for (count = 0; count < 4; count++) {
            bytes[count] = getc(object);
            if (bytes[count] == EOF) {
                break;
            }
        }
        if (count == 0) {
            break;                      /* end of file */
        }
        if (count < 4) {
            fprintf(stderr, "Object file '%s' is corrupt: its size is not "
                    "a multiple of 4 bytes\n", fileName);
            fclose(object);
            return 0;
        }
        if (programSize >= MEMORY_SIZE) {
            fprintf(stderr, "Object file '%s' is larger than memory (%ld "
                    "words)\n", fileName, MEMORY_SIZE);
            fclose(object);
            return 0;
        }
        /* low byte first */
        word = (unsigned long)bytes[0] |
               ((unsigned long)bytes[1] << 8) |
               ((unsigned long)bytes[2] << 16) |
               ((unsigned long)bytes[3] << 24);
        memory[programSize++] = toSigned32(word);
    }
    fclose(object);

    if (programSize == 0) {
        fprintf(stderr, "Object file '%s' contains no program\n", fileName);
        return 0;
    }
    return 1;
}

/* 4 words per row. zero rows after the program are shown as one "*" */
static void dumpMemory(const char *title)
{
    long end = programSize;
    long row;
    long i;
    int allZero;
    int skipping = 0;

    if (highestWritten + 1 > end) {
        end = highestWritten + 1;
    }
    printf("\nMemory dump %s (addresses 00000000..%08lX):\n", title,
           (unsigned long)(end - 1));

    for (row = 0; row < end; row += DUMP_WORDS_PER_ROW) {
        allZero = 1;
        for (i = row; i < row + DUMP_WORDS_PER_ROW && i < end; i++) {
            if (memory[i] != 0) {
                allZero = 0;
            }
        }
        if (allZero && row >= programSize) {
            if (!skipping) {
                printf("*\n");
                skipping = 1;
            }
            continue;
        }
        skipping = 0;
        printf("%08lX ", (unsigned long)row);
        for (i = row; i < row + DUMP_WORDS_PER_ROW && i < end; i++) {
            printf(" %08lX", (unsigned long)memory[i] & WORD_MASK);
        }
        printf("\n");
    }
}

static void printRegisters(void)
{
    printf("A  = %08lX (%ld)\n", (unsigned long)regA & WORD_MASK, regA);
    printf("B  = %08lX (%ld)\n", (unsigned long)regB & WORD_MASK, regB);
    printf("PC = %08lX\n", (unsigned long)regPC & WORD_MASK);
    printf("SP = %08lX\n", (unsigned long)regSP & WORD_MASK);
}

static void printInstructionSet(void)
{
    int opcode;

    printf("IITPSx instruction set\n");
    printf("  %-6s  %-7s  %-8s  %s\n", "Opcode", "Name", "Operand",
           "Meaning");
    for (opcode = 0; opcode < OPCODE_COUNT; opcode++) {
        printf("  %6d  %-7s  %-8s  %s\n", opcode,
               opcodeTable[opcode].mnemonic,
               opcodeTable[opcode].operandType == OPERAND_NONE ? "-" :
               opcodeTable[opcode].operandType == OPERAND_VALUE ? "value" :
               "offset",
               opcodeTable[opcode].meaning);
    }
    printf("  Encoding: word = (operand << 8) | opcode, operand is a signed "
           "24-bit number.\n");
}

/* ---- the processor ---- */

/* one instruction (PC already +1).
 * returns 1 go on, 0 HALT, -1 error (see errorText) */
static int executeInstruction(int opcode, long operand)
{
    long address;

    switch (opcode) {
    case OP_LDC:
        regB = regA;
        regA = operand;
        break;
    case OP_ADC:
        regA = add32(regA, operand);
        break;
    case OP_LDL:
        address = add32(regSP, operand);
        if (!checkAddress(address, "ldl")) {
            return -1;
        }
        regB = regA;
        regA = memory[address];
        break;
    case OP_STL:
        address = add32(regSP, operand);
        if (!checkAddress(address, "stl")) {
            return -1;
        }
        storeWord(address, regA);
        regA = regB;
        break;
    case OP_LDNL:
        address = add32(regA, operand);
        if (!checkAddress(address, "ldnl")) {
            return -1;
        }
        regA = memory[address];
        break;
    case OP_STNL:
        address = add32(regA, operand);
        if (!checkAddress(address, "stnl")) {
            return -1;
        }
        storeWord(address, regB);
        break;
    case OP_ADD:
        regA = add32(regB, regA);
        break;
    case OP_SUB:
        regA = subtract32(regB, regA);
        break;
    case OP_SHL:
    case OP_SHR:
        if (regA < 0 || regA > 31) {
            runtimeError("shift amount %ld is outside 0..31", regA);
            return -1;
        }
        regA = (opcode == OP_SHL) ? shiftLeft32(regB, regA)
                                  : shiftRight32(regB, regA);
        break;
    case OP_ADJ:
        regSP = add32(regSP, operand);
        break;
    case OP_A2SP:
        regSP = regA;
        regA = regB;
        break;
    case OP_SP2A:
        regB = regA;
        regA = regSP;
        break;
    case OP_CALL:                       /* A = return address */
        regB = regA;
        regA = regPC;
        regPC = regPC + operand;
        break;
    case OP_RETURN:
        regPC = regA;
        regA = regB;
        break;
    case OP_BRZ:
        if (regA == 0) {
            regPC = regPC + operand;
        }
        break;
    case OP_BRLZ:
        if (regA < 0) {
            regPC = regPC + operand;
        }
        break;
    case OP_BR:
        regPC = regPC + operand;
        break;
    case OP_HALT:
        return 0;
    case OP_MUL:
        regA = multiply32(regB, regA);
        break;
    case OP_DIV:
        if (regA == 0) {
            runtimeError("division by zero (B = %ld, A = 0)", regB);
            return -1;
        }
        /* -2147483648 / -1 does not fit in 32 bits */
        if (regB == -2147483647L - 1L && regA == -1) {
            runtimeError("division overflow: %ld / %ld does not fit in "
                         "32 bits", regB, regA);
            return -1;
        }
        regA = regB / regA;     /* rounds towards zero: -17 / 5 = -3 */
        break;
    default:
        runtimeError("invalid opcode %d (data executed as code?)", opcode);
        return -1;
    }
    return 1;
}

/* fetch - decode - execute loop. returns 1 on HALT, 0 on error */
static int runProgram(long instructionLimit, int trace)
{
    unsigned long word;
    int opcode;
    long operand;
    long instructionPC;
    int status;
    char text[64];

    if (trace) {
        printf("\n%8s  %-8s  %-8s  %-26s  %-8s  %-8s  %-8s  %s\n", "Step",
               "PC", "Word", "Instruction", "A", "B", "SP", "Memory write");
    }

    for (;;) {
        /* no HALT, or a bad branch/return */
        if (regPC < 0 || regPC >= programSize) {
            errorPC = regPC;
            errorHasWord = 0;
            runtimeError("PC = %08lX is outside the program "
                         "(00000000..%08lX): missing HALT, or a bad "
                         "branch or return address",
                         (unsigned long)regPC & WORD_MASK,
                         (unsigned long)(programSize - 1));
            return 0;
        }
        if (instructionCount >= instructionLimit) {
            errorPC = regPC;
            errorWord = (unsigned long)memory[regPC] & WORD_MASK;
            errorHasWord = 1;
            runtimeError("instruction limit of %ld reached (infinite "
                         "loop?)", instructionLimit);
            return 0;
        }

        /* fetch, decode */
        instructionPC = regPC;
        word = (unsigned long)memory[regPC] & WORD_MASK;
        opcode = (int)(word & 0xFF);
        operand = decodeOperand(word);

        /* PC++ before execute */
        regPC++;
        instructionCount++;

        lastWriteAddress = -1;
        status = executeInstruction(opcode, operand);

        if (trace) {
            disassemble(word, instructionPC, text);
            printf("%8ld  %08lX  %08lX  %-26s  %08lX  %08lX  %08lX",
                   instructionCount, (unsigned long)instructionPC, word, text,
                   (unsigned long)regA & WORD_MASK,
                   (unsigned long)regB & WORD_MASK,
                   (unsigned long)regSP & WORD_MASK);
            if (lastWriteAddress >= 0) {
                printf("  [%08lX] = %08lX", (unsigned long)lastWriteAddress,
                       (unsigned long)lastWriteValue & WORD_MASK);
            }
            printf("\n");
        }

        if (status == 0) {
            return 1;
        }
        if (status < 0) {
            errorPC = instructionPC;
            errorWord = word;
            errorHasWord = 1;
            return 0;
        }
    }
}

/* ---- main ---- */

static void printUsage(const char *programName)
{
    fprintf(stderr,
            "IITPSx emulator\n"
            "Usage: %s [options] program.o\n"
            "  -trace     show every instruction as it executes, with A, B,\n"
            "             SP and any memory write\n"
            "  -before    memory dump before execution\n"
            "  -after     memory dump after execution\n"
            "  -limit N   stop after N instructions (default %ld)\n"
            "  -isa       show the instruction set\n",
            programName, DEFAULT_INSTRUCTION_LIMIT);
}

int main(int argc, char *argv[])
{
    const char *objectFileName = NULL;
    int trace = 0;
    int dumpBefore = 0;
    int dumpAfter = 0;
    int showIsa = 0;
    long instructionLimit = DEFAULT_INSTRUCTION_LIMIT;
    int halted;
    int i;
    char *end;
    char text[64];

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-trace") == 0) {
            trace = 1;
        } else if (strcmp(argv[i], "-before") == 0) {
            dumpBefore = 1;
        } else if (strcmp(argv[i], "-after") == 0) {
            dumpAfter = 1;
        } else if (strcmp(argv[i], "-isa") == 0) {
            showIsa = 1;
        } else if (strcmp(argv[i], "-limit") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Option -limit needs a number\n");
                return 2;
            }
            instructionLimit = strtol(argv[++i], &end, 10);
            if (*end != '\0' || instructionLimit <= 0) {
                fprintf(stderr, "Invalid instruction limit '%s'\n", argv[i]);
                return 2;
            }
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "Unknown option '%s'\n", argv[i]);
            printUsage(argv[0]);
            return 2;
        } else if (objectFileName == NULL) {
            objectFileName = argv[i];
        } else {
            fprintf(stderr, "Only one object file can be given\n");
            return 2;
        }
    }

    if (showIsa) {
        printInstructionSet();
        if (objectFileName == NULL) {
            return 0;
        }
    }
    if (objectFileName == NULL) {
        printUsage(argv[0]);
        return 2;
    }

    if (!loadObjectFile(objectFileName)) {
        return 2;
    }
    printf("Loaded %ld word(s) from %s\n", programSize, objectFileName);

    if (dumpBefore) {
        dumpMemory("before execution");
    }

    halted = runProgram(instructionLimit, trace);

    if (halted) {
        printf("\nProgram halted normally after %ld instruction(s).\n",
               instructionCount);
    } else {
        printf("\nRuntime error after %ld instruction(s): %s\n",
               instructionCount, errorText);
        if (errorHasWord) {
            disassemble(errorWord, errorPC, text);
            printf("  at PC = %08lX, word = %08lX (%s)\n",
                   (unsigned long)errorPC & WORD_MASK, errorWord, text);
        }
    }
    printRegisters();

    if (dumpAfter) {
        dumpMemory(halted ? "after execution" : "after the error");
    }

    return halted ? 0 : 1;
}
