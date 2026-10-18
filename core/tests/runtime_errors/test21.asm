; test21 - Runtime error test: return to a bad address
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: my own work for the CS2102 mini project.
; runtime error: return address overwritten, return jumps to 100.
; EXPECTED RESULT: assembles
; EXPECTED RESULT: runtime-error PC = 00000064 is outside the program
        ldc 0x1000
        a2sp
        call proc       ; A = return address (3)
        HALT
proc:   ldc 100         ; bug: return address lost
        return          ; PC = 100
