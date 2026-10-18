; test16 - Assembler error test: every kind of assembly error
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: my own work for the CS2102 mini project.
; every kind of assembly error, 28 in one file. unused labels are only warnings.
; EXPECTED RESULT: assembly-error 28
; EXPECTED RESULT: asm-message duplicate label 'start' (first defined on line 35)
; EXPECTED RESULT: asm-message invalid label name '2nd'
; EXPECTED RESULT: asm-message invalid label name 'my_value'
; EXPECTED RESULT: asm-message undefined label 'nowhere'
; EXPECTED RESULT: asm-message is longer than 64 characters
; EXPECTED RESULT: asm-message missing operand ('ldc' needs one)
; EXPECTED RESULT: asm-message unexpected operand '1' ('HALT' takes no operand)
; EXPECTED RESULT: asm-message unexpected text '7' after operand '5'
; EXPECTED RESULT: asm-message '12abc' is not a valid number
; EXPECTED RESULT: asm-message '0x' is not a valid number
; EXPECTED RESULT: asm-message operand 8388608 does not fit in 24 bits
; EXPECTED RESULT: asm-message operand -8388609 does not fit in 24 bits
; EXPECTED RESULT: asm-message number '0x100000000' does not fit in 32 bits
; EXPECTED RESULT: asm-message number '-2147483649' does not fit in 32 bits
; EXPECTED RESULT: asm-message operand 9999984 does not fit in 24 bits
; EXPECTED RESULT: asm-message operand 2147483647 does not fit in 24 bits
; EXPECTED RESULT: asm-message invalid operand ',5'
; EXPECTED RESULT: asm-message invalid operand '@'
; EXPECTED RESULT: asm-message 'my_value' is not a valid label name
; EXPECTED RESULT: asm-message 'thisLabelIsFarTooLongToBeAcceptedByTheAssemblerBecauseItHasOver6' is not a valid label name
; EXPECTED RESULT: asm-message unknown mnemonic 'fibble'
; EXPECTED RESULT: asm-message unknown mnemonic '//'
; EXPECTED RESULT: asm-message SET must follow a label
; EXPECTED RESULT: asm-message invalid SET value 'abc'
; EXPECTED RESULT: asm-message invalid SET value '5, 6'
; EXPECTED RESULT: asm-message missing operand for SET
; EXPECTED RESULT: asm-message undefined label 'hello'
; EXPECTED RESULT: asm-message line is longer than 512 characters
; EXPECTED RESULT: asm-message label 'unused' is defined but never used
start:  ldc 1
start:  ldc 2           ; duplicate label
2nd:    ldc 3           ; a label must start with a letter
my_value: ldc 4         ; '_' is not a letter or digit
        br nowhere      ; no label called nowhere
thisLabelIsFarTooLongToBeAcceptedByTheAssemblerBecauseItHasOver64Chars: ldc 5
; operand errors
        ldc             ; missing operand
        HALT 1          ; HALT takes no operand
        adc 5 7         ; extra text after the operand
        ldc 12abc       ; not a number
        ldc 0x          ; incomplete hex number
        ldc 8388608     ; 2^23 is one too large for 24 bits
        adc -8388609    ; one too small for 24 bits
        data 0x100000000 ; does not fit in a 32-bit word
        data -2147483649 ; below the smallest 32-bit number
        br far          ; target too far for a 24-bit offset
        br 2147483647   ; offset far outside 24 bits
        ldc ,5          ; nothing before the comma
        ldc @           ; not a label and not a number
        ldc my_value    ; '_' makes this an invalid label name
        ldc thisLabelIsFarTooLongToBeAcceptedByTheAssemblerBecauseItHasOver64Chars ; too long
; mnemonic and SET errors
        fibble          ; no such instruction
        // a C comment  ; comments start with ';'
        SET 10          ; SET needs a label
value:  SET abc         ; SET needs a number
pair:   SET 5, 6        ; SET takes one number
empty:  SET             ; SET needs a value
        data hello      ; no label called hello
        LdC value       ; mixed case is fine (not an error)
; a line longer than 512 characters
        ldc 1 ; xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
unused: HALT
far:    SET 10000000
