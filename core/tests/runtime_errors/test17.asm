; test17 - Runtime error test: division by zero
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: my own work for the CS2102 mini project.
; runtime error: division by zero (mean of an empty list).
; EXPECTED RESULT: assembles
; EXPECTED RESULT: runtime-error division by zero (B = 0, A = 0)
        ldc sum
        ldnl 0
        ldc count
        ldnl 0          ; B = sum, A = count = 0
        div             ; error: division by zero
        ldc mean
        stnl 0
        HALT
sum:    data 0
count:  data 0
mean:   data 0
