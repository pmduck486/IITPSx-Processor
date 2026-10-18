/*
 * ASM.C - TWO PASS ASSEMBLER FOR THE IITPSX PROCESSOR
 *
 * AUTHOR : PINAKPANI MANDAL
 * ROLL NO: 2501CS56
 * COURSE : CS2102, IIT PATNA
 *
 * DECLARATION: I DECLARE THAT THIS PROGRAM IS MY OWN WORK, WRITTEN FOR
 * THE CS2102 MINI PROJECT, AND THAT I CAN EXPLAIN EVERY PART OF IT.
 *
 * BUILD: gcc -std=c89 -pedantic -W -Wall -Wpointer-arith -Wwrite-strings
 *            -Wstrict-prototypes asm.c -o asm
 * USAGE: asm prog.asm   ->  prog.o (ONLY IF NO ERRORS), prog.lst, prog.log
 *
 * PASS 1: ADDRESSES AND LABEL TABLE, NO MACHINE CODE.
 * PASS 2: MACHINE CODE AND LISTING, UNDEFINED LABELS ARE ERRORS.
 * WORD = (OPERAND << 8) | OPCODE, OPERAND IS 24 BIT SIGNED.
 */

#include <stdio.h>      
#include <stdlib.h>     
#include <string.h>     
#include <ctype.h>      /* isspace, isalpha, isdigit, tolower */
#include <errno.h>      /* errno = ERANGE when strtoul overflows */
#include <stdarg.h>     /* va_list, ... : printf-style report() */

/* limits */
#define MAX_LINE_LENGTH     512
#define MAX_LABEL_LENGTH    64
#define MAX_LABELS          16384
#define MAX_MESSAGES        10000
#define MAX_MESSAGE_LENGTH  256
#define MAX_PROGRAM_WORDS   65536L
#define MAX_FILENAME_LENGTH 1024

/* range of a 24 bit operand */
#define OPERAND_MIN (-8388608L)
#define OPERAND_MAX 8388607L

/* ---- instruction table ---- */

typedef enum {
    OPERAND_NONE,       /* add */
    OPERAND_VALUE,      /* ldc 5, ldc x */
    OPERAND_OFFSET      /* branches: label -> target - (PC + 1) */
} OperandType;

/* data and SET are not real instructions */
#define OPCODE_DATA (-1)
#define OPCODE_SET  (-2)

#define OPCODE_BR   17
#define OPCODE_HALT 18

typedef struct {
    const char *mnemonic;
    int opcode;
    OperandType operandType;
} InstructionInfo;

static const InstructionInfo instructionTable[] = {
    { "data",   OPCODE_DATA, OPERAND_VALUE  },  /* reserve a word */
    { "ldc",    0,           OPERAND_VALUE  },  /* B := A; A := value */
    { "adc",    1,           OPERAND_VALUE  },  /* A := A + value */
    { "ldl",    2,           OPERAND_VALUE  },  /* B := A; A := mem[SP+off] */
    { "stl",    3,           OPERAND_VALUE  },  /* mem[SP+off] := A; A := B */
    { "ldnl",   4,           OPERAND_VALUE  },  /* A := mem[A+off] */
    { "stnl",   5,           OPERAND_VALUE  },  /* mem[A+off] := B */
    { "add",    6,           OPERAND_NONE   },  /* A := B + A */
    { "sub",    7,           OPERAND_NONE   },  /* A := B - A */
    { "shl",    8,           OPERAND_NONE   },  /* A := B << A */
    { "shr",    9,           OPERAND_NONE   },  /* A := B >> A */
    { "adj",    10,          OPERAND_VALUE  },  /* SP := SP + value */
    { "a2sp",   11,          OPERAND_NONE   },  /* SP := A; A := B */
    { "sp2a",   12,          OPERAND_NONE   },  /* B := A; A := SP */
    { "call",   13,          OPERAND_OFFSET },  /* B := A; A := PC; PC += off */
    { "return", 14,          OPERAND_NONE   },  /* PC := A; A := B */
    { "brz",    15,          OPERAND_OFFSET },  /* if A == 0, PC += off */
    { "brlz",   16,          OPERAND_OFFSET },  /* if A < 0, PC += off */
    { "br",     17,          OPERAND_OFFSET },  /* PC += off */
    { "HALT",   18,          OPERAND_NONE   },  /* stop */
    { "mul",    19,          OPERAND_NONE   },  /* A := B * A */
    { "div",    20,          OPERAND_NONE   },  /* A := B / A */
    { "SET",    OPCODE_SET,  OPERAND_VALUE  }   /* label := value */
};

#define INSTRUCTION_COUNT \
    ((int)(sizeof instructionTable / sizeof instructionTable[0]))

/* ---- labels --- */

typedef struct {
    char name[MAX_LABEL_LENGTH + 1];
    long value;             /* address or the SET value */
    int  definedOnLine;
    int  isSetValue;
    int  used;
} Label;

static Label labelTable[MAX_LABELS];
static int   labelCount = 0;

/* ---- errors and warnings -- */

typedef struct {
    int  lineNumber;        /* 0 = whole program */
    int  isError;           /* 1 error, 0 warning */
    int  sequence;          /* keeps the sort stable */
    char text[MAX_MESSAGE_LENGTH];
} Message;

static Message messages[MAX_MESSAGES];
static int     messageCount = 0;
static int     errorCount   = 0;
static int     warningCount = 0;

/* ---- generated code ---- */

static unsigned long programWords[MAX_PROGRAM_WORDS];
static long          programSize = 0;
static int           haltSeen    = 0;

/* one source line in pieces */
typedef struct {
    int  hasLabel;
    char label[MAX_LINE_LENGTH + 1];
    char mnemonic[MAX_LINE_LENGTH + 1];
    char operandText[MAX_LINE_LENGTH + 1];  /* all of it after the mnemonic */
    char operand[MAX_LINE_LENGTH + 1];      /* just the first token */
    char extra[MAX_LINE_LENGTH + 1];        /* left over, should be empty */
} ParsedLine;

static const char *sourceFileName = "";

/* ---- helper functions ---- */

/* low 32 bits of x as a signed number */
static long toSigned32(unsigned long x)
{
    x &= 0xFFFFFFFFUL;
    if (x & 0x80000000UL) {
        return -(long)((~x) & 0x7FFFFFFFUL) - 1L;
    }
    return (long)x;
}

/* strcmp ignoring case (no strcasecmp in C89) */
static int equalsIgnoreCase(const char *first, const char *second)
{
    while (*first != '\0' && *second != '\0') {
        if (tolower((unsigned char)*first) != tolower((unsigned char)*second)) {
            return 0;
        }
        first++;
        second++;
    }
    return *first == *second;
}

/* copy without leading/trailing spaces */
static void copyTrimmed(char *destination, const char *source)
{
    const char *end;
    size_t length;

    while (isspace((unsigned char)*source)) {
        source++;
    }
    end = source + strlen(source);
    while (end > source && isspace((unsigned char)end[-1])) {
        end--;
    }
    length = (size_t)(end - source);
    memcpy(destination, source, length);
    destination[length] = '\0';
}

/* letter, then letters or digits */
static int isValidLabelName(const char *name)
{
    size_t length = strlen(name);
    size_t i;

    if (length == 0 || length > MAX_LABEL_LENGTH) {
        return 0;
    }
    if (!isalpha((unsigned char)name[0])) {
        return 0;
    }
    for (i = 1; i < length; i++) {
        if (!isalnum((unsigned char)name[i])) {
            return 0;
        }
    }
    return 1;
}

/* ---- messages ---- */

/* store an error/warning, printed later. used %.64s for strings */
static void report(int lineNumber, int isError, const char *format, ...)
{
    char buffer[1024];
    size_t length;
    va_list arguments;

    if (isError) {
        errorCount++;
    } else {
        warningCount++;
    }
    if (messageCount >= MAX_MESSAGES) {
        return;                     /* counted but not stored */
    }

    va_start(arguments, format);
    vsprintf(buffer, format, arguments);
    va_end(arguments);

    messages[messageCount].lineNumber = lineNumber;
    messages[messageCount].isError    = isError;
    messages[messageCount].sequence   = messageCount;
    length = strlen(buffer);
    if (length > MAX_MESSAGE_LENGTH - 1) {
        length = MAX_MESSAGE_LENGTH - 1;
    }
    memcpy(messages[messageCount].text, buffer, length);
    messages[messageCount].text[length] = '\0';
    messageCount++;
}

/* for qsort: by line, then in the order made */
static int compareMessages(const void *first, const void *second)
{
    const Message *a = (const Message *)first;
    const Message *b = (const Message *)second;

    if (a->lineNumber != b->lineNumber) {
        return a->lineNumber < b->lineNumber ? -1 : 1;
    }
    return a->sequence < b->sequence ? -1 : (a->sequence > b->sequence);
}

/* file:line: error: text */
static void printMessage(FILE *output, const Message *message)
{
    if (message->lineNumber > 0) {
        fprintf(output, "%s:%d: %s: %s\n", sourceFileName,
                message->lineNumber,
                message->isError ? "error" : "warning", message->text);
    } else {
        fprintf(output, "%s: %s: %s\n", sourceFileName,
                message->isError ? "error" : "warning", message->text);
    }
}

static void listMessage(FILE *listing, const Message *message)
{
    fprintf(listing, "                   *** %s: %s\n",
            message->isError ? "error" : "warning", message->text);
}

/* messages of one line, printed under it in the listing (pass 2) */
static void listMessagesForLine(FILE *listing, int lineNumber)
{
    int i;

    for (i = 0; i < messageCount; i++) {
        if (messages[i].lineNumber == lineNumber) {
            listMessage(listing, &messages[i]);
        }
    }
}

/* ---- table lookups ---- */

/* mnemonic -> table entry, or NULL */
static const InstructionInfo *findInstruction(const char *mnemonic)
{
    int i;

    for (i = 0; i < INSTRUCTION_COUNT; i++) {
        if (equalsIgnoreCase(instructionTable[i].mnemonic, mnemonic)) {
            return &instructionTable[i];
        }
    }
    return NULL;
}

/* label by name (case sensitive), or NULL */
static Label *findLabel(const char *name)
{
    int i;

    for (i = 0; i < labelCount; i++) {
        if (strcmp(labelTable[i].name, name) == 0) {
            return &labelTable[i];
        }
    }
    return NULL;
}

/* label at this address, for "br loop" in the listing. skips SET labels */
static const Label *findLabelAtAddress(long address)
{
    int i;

    for (i = 0; i < labelCount; i++) {
        if (!labelTable[i].isSetValue && labelTable[i].value == address) {
            return &labelTable[i];
        }
    }
    return NULL;
}

/* pass 1: check a label and add it to the table */
static void defineLabel(const char *name, long value, int lineNumber)
{
    Label *existing;

    if (strlen(name) > MAX_LABEL_LENGTH) {
        report(lineNumber, 1, "label '%.64s...' is longer than %d characters",
               name, MAX_LABEL_LENGTH);
        return;
    }
    if (!isValidLabelName(name)) {
        report(lineNumber, 1, "invalid label name '%.64s' (must start with "
               "a letter and contain only letters and digits)", name);
        return;
    }
    existing = findLabel(name);
    if (existing != NULL) {
        report(lineNumber, 1, "duplicate label '%.64s' (first defined on "
               "line %d)", name, existing->definedOnLine);
        return;
    }
    if (labelCount >= MAX_LABELS) {
        report(lineNumber, 1, "too many labels (limit %d)", MAX_LABELS);
        return;
    }
    strcpy(labelTable[labelCount].name, name);
    labelTable[labelCount].value         = value;
    labelTable[labelCount].definedOnLine = lineNumber;
    labelTable[labelCount].isSetValue    = 0;
    labelTable[labelCount].used          = 0;
    labelCount++;
}

/* ---- operands ---- */

/* decimal, 0x hex or 0 octal, with sign. 0xFFFFFFFF = -1.
 * returns 1 ok, 0 not a number, -1 too big for 32 bits */
static int parseNumber(const char *text, long *value)
{
    const char *digits = text;
    int negative = 0;
    unsigned long magnitude;
    char *end;

    if (*digits == '+' || *digits == '-') {
        negative = (*digits == '-');
        digits++;
    }
    if (!isdigit((unsigned char)*digits)) {
        return 0;
    }

    errno = 0;
    magnitude = strtoul(digits, &end, 0);
    if (*end != '\0') {
        return 0;           /* e.g. 08ge, 12abc */
    }
    /* ERANGE on 32 bit long, the compare on 64 bit long */
    if (errno == ERANGE || magnitude > 0xFFFFFFFFUL) {
        return -1;
    }
    if (negative && magnitude > 0x80000000UL) {
        return -1;
    }

    if (negative) {
        magnitude = 0UL - magnitude;    /* two's complement */
    }
    *value = toSigned32(magnitude);
    return 1;
}

/* pass 2: value of a number or label operand. returns 0 on error */
static int evaluateOperand(const char *text, int lineNumber, long *value,
                           int *isLabel)
{
    Label *label;
    int status;

    *isLabel = 0;
    if (*text == '+' || *text == '-' || isdigit((unsigned char)*text)) {
        status = parseNumber(text, value);
        if (status == 0) {
            report(lineNumber, 1, "'%.64s' is not a valid number", text);
        } else if (status < 0) {
            report(lineNumber, 1, "number '%.64s' does not fit in 32 bits",
                   text);
        }
        return status == 1;
    }
    if (!isValidLabelName(text)) {
        if (isalpha((unsigned char)*text)) {
            report(lineNumber, 1, "'%.64s' is not a valid label name "
                   "(letters and digits only)", text);
        } else {
            report(lineNumber, 1, "invalid operand '%.64s'", text);
        }
        return 0;
    }
    label = findLabel(text);
    if (label == NULL) {
        report(lineNumber, 1, "undefined label '%.64s'", text);
        return 0;
    }
    label->used = 1;
    *value = label->value;
    *isLabel = 1;
    return 1;
}

/* ---- reading lines ---- */

/* read one line, returns 0 at end of file. too long lines are skipped */
static int readSourceLine(FILE *source, char *buffer, int *lineNumber,
                          int pass)
{
    int next;
    size_t length;

    if (fgets(buffer, MAX_LINE_LENGTH + 2, source) == NULL) {
        return 0;
    }
    (*lineNumber)++;

    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        length--;
    } else if (!feof(source)) {
        /*if buffer full: skip the rest of the line */
        next = getc(source);
        while (next != '\n' && next != EOF) {
            length++;
            next = getc(source);
        }
    }

    if (length > MAX_LINE_LENGTH) {
        if (pass == 1) {
            report(*lineNumber, 1, "line is longer than %d characters",
                   MAX_LINE_LENGTH);
        }
        buffer[0] = '\0';
    }
    return 1;
}

/* "loop: br loop ; x" -> label loop, mnemonic br, operand loop.
 * operand ends at space or ','; the rest goes to extra */
static void splitLine(char *line, ParsedLine *parsed)
{
    char *comment;
    char *colon;
    char *rest;
    char *start;
    size_t length;

    parsed->hasLabel = 0;
    parsed->label[0] = parsed->mnemonic[0] = '\0';
    parsed->operandText[0] = parsed->operand[0] = parsed->extra[0] = '\0';

    comment = strchr(line, ';');
    if (comment != NULL) {
        *comment = '\0';
    }

    colon = strchr(line, ':');
    if (colon != NULL) {
        *colon = '\0';
        copyTrimmed(parsed->label, line);
        parsed->hasLabel = 1;
        rest = colon + 1;
    } else {
        rest = line;
    }

    /* mnemonic */
    while (isspace((unsigned char)*rest)) {
        rest++;
    }
    start = rest;
    while (*rest != '\0' && !isspace((unsigned char)*rest)) {
        rest++;
    }
    length = (size_t)(rest - start);
    memcpy(parsed->mnemonic, start, length);
    parsed->mnemonic[length] = '\0';

    copyTrimmed(parsed->operandText, rest);

    /* operand */
    while (isspace((unsigned char)*rest)) {
        rest++;
    }
    start = rest;
    while (*rest != '\0' && *rest != ',' && !isspace((unsigned char)*rest)) {
        rest++;
    }
    length = (size_t)(rest - start);
    memcpy(parsed->operand, start, length);
    parsed->operand[length] = '\0';

    copyTrimmed(parsed->extra, rest);
}

/* ---- one statement ---- */

/* "label: SET value". no word, only sets the label */
static void handleSet(const ParsedLine *parsed, int pass, int lineNumber,
                      long address, FILE *listing)
{
    Label *label;
    long value;

    if (pass == 1) {
        if (!parsed->hasLabel) {
            report(lineNumber, 1, "SET must follow a label, e.g. "
                   "'size: SET 10'");
            return;
        }
        defineLabel(parsed->label, address, lineNumber);
        if (parsed->operand[0] == '\0' && parsed->extra[0] == '\0') {
            report(lineNumber, 1, "missing operand for SET");
            return;
        }
        if (parsed->operand[0] == '\0' || parsed->extra[0] != '\0') {
            report(lineNumber, 1, "invalid SET value '%.64s'",
                   parsed->operandText);
            return;
        }
        if (parseNumber(parsed->operand, &value) != 1) {
            report(lineNumber, 1, "invalid SET value '%.64s' (must be a "
                   "32-bit number)", parsed->operand);
            return;
        }
        label = findLabel(parsed->label);
        /* not for a duplicate, keep the first one */
        if (label != NULL && label->definedOnLine == lineNumber) {
            label->value = value;
            label->isSetValue = 1;
        }
    } else if (listing != NULL) {
        label = parsed->hasLabel ? findLabel(parsed->label) : NULL;
        if (label != NULL && label->isSetValue &&
            label->definedOnLine == lineNumber) {
            fprintf(listing, "%08lX           %s: SET %s    ; %s = %ld\n",
                    (unsigned long)address, parsed->label,
                    parsed->operandText, parsed->label, label->value);
        } else {
            fprintf(listing, "%08lX           %s%sSET %s\n",
                    (unsigned long)address, parsed->label,
                    parsed->hasLabel ? ": " : "", parsed->operandText);
        }
    }
}

/* pass 2: check operand, make the word, write the listing line */
static void assembleStatement(const InstructionInfo *info,
                              const ParsedLine *parsed, long address,
                              int lineNumber, FILE *listing)
{
    long operandValue = 0;
    unsigned long word = 0;
    int ok = 1;
    int operandIsLabel = 0;
    const Label *target;
    char shownOperand[MAX_LINE_LENGTH + 1];

    shownOperand[0] = '\0';

    if (info == NULL) {
        report(lineNumber, 1, "unknown mnemonic '%.64s'", parsed->mnemonic);
        ok = 0;
    } else if (info->operandType == OPERAND_NONE) {
        if (parsed->operandText[0] != '\0') {
            report(lineNumber, 1, "unexpected operand '%.64s' ('%s' takes "
                   "no operand)", parsed->operandText, info->mnemonic);
            ok = 0;
        }
    } else if (parsed->operandText[0] == '\0') {
        report(lineNumber, 1, "missing operand ('%s' needs one)",
               info->mnemonic);
        ok = 0;
    } else if (parsed->operand[0] == '\0') {
        report(lineNumber, 1, "invalid operand '%.64s'",
               parsed->operandText);
        ok = 0;
    } else if (parsed->extra[0] != '\0') {
        report(lineNumber, 1, "unexpected text '%.64s' after operand "
               "'%.64s'", parsed->extra, parsed->operand);
        ok = 0;
    } else if (!evaluateOperand(parsed->operand, lineNumber,
                                &operandValue, &operandIsLabel)) {
        ok = 0;
    }

    if (ok && info->opcode == OPCODE_DATA) {
        word = (unsigned long)operandValue & 0xFFFFFFFFUL;
        strcpy(shownOperand, parsed->operand);
    } else if (ok) {
        if (info->operandType == OPERAND_OFFSET) {
            /* label -> offset. PC is already address + 1 when it runs.
             * a number like "br 7" is the offset already */
            if (operandIsLabel) {
                operandValue = toSigned32((unsigned long)operandValue -
                                          (unsigned long)(address + 1));
            }
            if (operandValue == -1 && info->opcode == OPCODE_BR) {
                report(lineNumber, 0, "'br %.64s' branches to itself "
                       "(infinite loop)", parsed->operand);
            }
            /* show target label; only for 24 bit offsets so it can't overflow */
            target = NULL;
            if (operandValue >= OPERAND_MIN && operandValue <= OPERAND_MAX) {
                target = findLabelAtAddress(address + 1 + operandValue);
            }
            if (target != NULL) {
                strcpy(shownOperand, target->name);
            } else {
                sprintf(shownOperand, "%ld", operandValue);
            }
        } else if (info->operandType == OPERAND_VALUE) {
            strcpy(shownOperand, parsed->operand);
        }

        if (operandValue < OPERAND_MIN || operandValue > OPERAND_MAX) {
            report(lineNumber, 1, "operand %ld does not fit in 24 bits "
                   "(%ld..%ld)", operandValue, OPERAND_MIN, OPERAND_MAX);
            ok = 0;
        } else {
            word = (((unsigned long)operandValue & 0xFFFFFFUL) << 8) |
                   (unsigned long)info->opcode;
            if (info->opcode == OPCODE_HALT) {
                haltSeen = 1;
            }
        }
    }

    if (address < MAX_PROGRAM_WORDS) {
        programWords[address] = ok ? word : 0UL;
    }

    if (listing != NULL) {
        if (ok) {
            fprintf(listing, "%08lX %08lX  %s%s%s\n", (unsigned long)address,
                    word, info->mnemonic, shownOperand[0] ? " " : "",
                    shownOperand);
        } else {
            fprintf(listing, "%08lX ????????  %s%s%s\n",
                    (unsigned long)address, parsed->mnemonic,
                    parsed->operandText[0] ? " " : "", parsed->operandText);
        }
    }
}

/* one line, either pass. returns words used (0 or 1) */
static int processLine(char *line, int lineNumber, long address, int pass,
                       FILE *listing)
{
    ParsedLine parsed;
    const InstructionInfo *info;

    splitLine(line, &parsed);
    /* no lookup for blank / comment / label only lines */
    info = parsed.mnemonic[0] != '\0' ? findInstruction(parsed.mnemonic)
                                      : NULL;

    if (info != NULL && info->opcode == OPCODE_SET) {
        handleSet(&parsed, pass, lineNumber, address, listing);
        return 0;
    }

    if (parsed.hasLabel) {
        if (pass == 1) {
            defineLabel(parsed.label, address, lineNumber);
        } else if (listing != NULL) {
            fprintf(listing, "%08lX           %s:\n", (unsigned long)address,
                    parsed.label);
        }
    }

    if (parsed.mnemonic[0] == '\0') {
        return 0;
    }

    /* even a bad line takes a word, so both passes give the same addresses */
    if (pass == 1 && address == MAX_PROGRAM_WORDS) {
        report(lineNumber, 1, "program is larger than %ld words",
               MAX_PROGRAM_WORDS);
    }
    if (pass == 2) {
        assembleStatement(info, &parsed, address, lineNumber, listing);
    }
    return 1;
}

/* ---- the passes ---- */

/* one pass over the file. same routine for pass 1 and 2 */
static void processFile(FILE *source, int pass, FILE *listing)
{
    char line[MAX_LINE_LENGTH + 2];
    int lineNumber = 0;
    long locationCounter = 0;

    rewind(source);
    while (readSourceLine(source, line, &lineNumber, pass)) {
        locationCounter += processLine(line, lineNumber, locationCounter,
                                       pass, listing);
        if (pass == 2 && listing != NULL) {
            listMessagesForLine(listing, lineNumber);
        }
    }
    if (pass == 2) {
        programSize = locationCounter < MAX_PROGRAM_WORDS ?
                      locationCounter : MAX_PROGRAM_WORDS;
    }
}

/* after pass 2: unused labels, no HALT */
static void checkWholeProgram(void)
{
    int i;

    for (i = 0; i < labelCount; i++) {
        if (!labelTable[i].used) {
            report(labelTable[i].definedOnLine, 0, "label '%.64s' is "
                   "defined but never used", labelTable[i].name);
        }
    }
    if (programSize == 0) {
        report(0, 0, "the program is empty (no instructions)");
    } else if (!haltSeen) {
        report(0, 0, "the program contains no HALT instruction");
    }
}

/* ---- output files ---- */

static void printLabelTable(FILE *output)
{
    int i;

    fprintf(output, "Label table (%d label%s):\n", labelCount,
            labelCount == 1 ? "" : "s");
    if (labelCount == 0) {
        return;
    }
    fprintf(output, "  %-20s %-10s %12s  %-7s %5s  %s\n",
            "Name", "Value", "(decimal)", "Kind", "Line", "Used");
    for (i = 0; i < labelCount; i++) {
        fprintf(output, "  %-20s %08lX %14ld  %-7s %5d  %s\n",
                labelTable[i].name,
                (unsigned long)labelTable[i].value & 0xFFFFFFFFUL,
                labelTable[i].value,
                labelTable[i].isSetValue ? "SET" : "address",
                labelTable[i].definedOnLine,
                labelTable[i].used ? "yes" : "no");
    }
}

/* .o file: 4 bytes per word, low byte first. returns 1 if ok */
static int writeObjectFile(const char *fileName)
{
    FILE *object;
    long i;
    unsigned long word;

    object = fopen(fileName, "wb");     /* binary, no newline changes */
    if (object == NULL) {
        fprintf(stderr, "Cannot create object file '%s'\n", fileName);
        return 0;
    }
    for (i = 0; i < programSize; i++) {
        word = programWords[i];
        putc((int)( word        & 0xFF), object);
        putc((int)((word >>  8) & 0xFF), object);
        putc((int)((word >> 16) & 0xFF), object);
        putc((int)((word >> 24) & 0xFF), object);
    }
    if (ferror(object)) {
        fclose(object);
        fprintf(stderr, "Error while writing '%s'\n", fileName);
        return 0;
    }
    return fclose(object) == 0;
}

/* .log file: messages, label table, summary. returns 1 if ok */
static int writeLogFile(const char *fileName, const char *summary)
{
    FILE *log;
    int i;

    log = fopen(fileName, "w");
    if (log == NULL) {
        fprintf(stderr, "Cannot create log file '%s'\n", fileName);
        return 0;
    }
    fprintf(log, "IITPSx assembler log for %s\n\n", sourceFileName);
    if (messageCount == 0) {
        fprintf(log, "No errors or warnings.\n");
    }
    for (i = 0; i < messageCount; i++) {
        printMessage(log, &messages[i]);
    }
    fprintf(log, "\n");
    printLabelTable(log);
    fprintf(log, "\n%s\n", summary);
    return fclose(log) == 0;
}

/* prog.asm -> prog.o etc. returns 0 if the name is too long */
static int makeOutputName(const char *sourceName, const char *extension,
                          char *outputName)
{
    const char *dot = strrchr(sourceName, '.');
    const char *slash = strrchr(sourceName, '/');
    const char *backslash = strrchr(sourceName, '\\');
    size_t baseLength;

    if (backslash != NULL && (slash == NULL || backslash > slash)) {
        slash = backslash;
    }
    if (dot == NULL || (slash != NULL && dot < slash)) {
        baseLength = strlen(sourceName);    /* no extension */
    } else {
        baseLength = (size_t)(dot - sourceName);
    }
    if (baseLength + strlen(extension) + 1 > MAX_FILENAME_LENGTH) {
        return 0;
    }
    memcpy(outputName, sourceName, baseLength);
    strcpy(outputName + baseLength, extension);
    return 1;
}

/* ---- main ---- */

int main(int argc, char *argv[])
{
    FILE *source;
    FILE *listing;
    char objectName[MAX_FILENAME_LENGTH];
    char listingName[MAX_FILENAME_LENGTH];
    char logName[MAX_FILENAME_LENGTH];
    char summary[MAX_FILENAME_LENGTH + 128];
    int objectWritten = 0;
    int logWritten;
    int i;

    if (argc != 2) {
        fprintf(stderr, "IITPSx two-pass assembler\n"
                        "Usage: %s program.asm\n"
                        "Writes program.o, program.lst and program.log\n",
                argv[0]);
        return 2;
    }
    sourceFileName = argv[1];

    if (!makeOutputName(sourceFileName, ".o", objectName) ||
        !makeOutputName(sourceFileName, ".lst", listingName) ||
        !makeOutputName(sourceFileName, ".log", logName)) {
        fprintf(stderr, "File name too long: %s\n", sourceFileName);
        return 2;
    }
    /* don't let "asm x.lst" overwrite its own source */
    if (strcmp(objectName, sourceFileName) == 0 ||
        strcmp(listingName, sourceFileName) == 0 ||
        strcmp(logName, sourceFileName) == 0) {
        fprintf(stderr, "The source file must not end in .o, .lst or "
                        ".log: %s\n", sourceFileName);
        return 2;
    }

    source = fopen(sourceFileName, "r");
    if (source == NULL) {
        fprintf(stderr, "Cannot open source file '%s'\n", sourceFileName);
        return 2;
    }

    /* pass 1 */
    processFile(source, 1, NULL);

    /* pass 2 */
    listing = fopen(listingName, "w");
    if (listing == NULL) {
        fprintf(stderr, "Cannot create listing file '%s'\n", listingName);
        fclose(source);
        return 2;
    }
    fprintf(listing, "IITPSx listing of %s\n", sourceFileName);
    fprintf(listing, "Address  Word      Statement\n");
    processFile(source, 2, listing);
    fclose(source);

    checkWholeProgram();
    qsort(messages, (size_t)messageCount, sizeof messages[0],
          compareMessages);

    fprintf(listing, "\n");
    printLabelTable(listing);
    fprintf(listing, "\n%d error(s), %d warning(s)\n", errorCount,
            warningCount);
    fclose(listing);

    /* .o only if no errors; delete an old one so it can't be run */
    if (errorCount == 0 && writeObjectFile(objectName)) {
        objectWritten = 1;
        sprintf(summary, "Assembled successfully: %ld word(s) written to "
                "%.900s (%d warning(s)).", programSize, objectName,
                warningCount);
    } else {
        remove(objectName);
        sprintf(summary, "Assembly failed: %d error(s), %d warning(s). "
                "No object file written.", errorCount, warningCount);
    }

    for (i = 0; i < messageCount; i++) {
        printMessage(stderr, &messages[i]);
    }
    if (errorCount + warningCount > messageCount) {
        fprintf(stderr, "(only the first %d messages are shown)\n",
                MAX_MESSAGES);
    }
    logWritten = writeLogFile(logName, summary);
    printf("%s\n", summary);

    /* exit 1 also if the .o or .log could not be written */
    return (objectWritten && logWritten) ? 0 : 1;
}
