; test19 - Runtime error test: data executed as code
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: my own work for the CS2102 mini project.
; runtime error: HALT is missing, so a data word is run as code.
; EXPECTED RESULT: assembles
; EXPECTED RESULT: asm-message the program contains no HALT instruction
; EXPECTED RESULT: runtime-error invalid opcode 153 (data executed as code?)
        ldc count
        ldnl 0          ; A = count
        adc 1           ; A = count + 1
                        ; bug: HALT is missing here
count:  data 0x99       ; runs as opcode 153
