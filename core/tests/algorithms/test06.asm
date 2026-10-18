; test06 - Adding n numbers: the sum of an array
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: my own work for the CS2102 mini project.
; sum of n numbers with a pointer loop. sum = 73.
; EXPECTED RESULT: halts
; EXPECTED RESULT: mem sum = 73
; EXPECTED RESULT: A = 73
        ldc arr
        ldc p
        stnl 0          ; p = arr
        ldc n
        ldnl 0
        ldc k
        stnl 0          ; k = n (numbers still to add)
        ldc 0
        ldc sum
        stnl 0          ; sum = 0
loop:   ldc k
        ldnl 0
        brz done        ; while (k != 0)
        ldc sum
        ldnl 0          ; A = sum
        ldc p
        ldnl 0          ; B = sum, A = p
        ldnl 0          ; A = *p
        add             ; A = sum + *p
        ldc sum
        stnl 0          ; sum = sum + *p
        ldc p
        ldnl 0
        adc 1
        ldc p
        stnl 0          ; p++
        ldc k
        ldnl 0
        adc -1
        ldc k
        stnl 0          ; k--
        br loop
done:   ldc sum
        ldnl 0          ; leave the sum in A
        HALT
n:      data 10
arr:    data 12
        data -7
        data 25
        data 3
        data 0
        data -15
        data 40
        data 8
        data -2
        data 9
sum:    data 0
p:      data 0
k:      data 0
