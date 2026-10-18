; test20 - Runtime error test: memory access outside memory
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: my own work for the CS2102 mini project.
; runtime error: a bad index makes a pointer negative, ldnl reads mem[-16].
; EXPECTED RESULT: assembles
; EXPECTED RESULT: runtime-error ldnl accesses address -16
        ldc table       ; A = address of table (4)
        adc -20         ; bug: index -20, A = -16
        ldnl 0          ; error: mem[-16]
        HALT
table:  data 5
