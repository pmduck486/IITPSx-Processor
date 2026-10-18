; test18 - Runtime error test: division overflow
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: my own work for the CS2102 mini project.
; runtime error: -2147483648 / -1 does not fit in 32 bits.
; EXPECTED RESULT: assembles
; EXPECTED RESULT: runtime-error division overflow: -2147483648 / -1 does not fit in 32 bits
        ldc min
        ldnl 0          ; A = -2147483648
        ldc -1          ; B = -2147483648, A = -1
        div             ; error
        HALT
min:    data -2147483648
