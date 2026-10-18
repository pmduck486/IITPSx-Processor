; test10 - Factorial computation, with a loop and with recursion
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: my own work for the CS2102 mini project.
; 5! with a loop = 120, 6! by recursion = 720.
; SP is never set here: emu starts SP near the top of memory, so the
; recursion's stack frames go there (see the memory dump in the .log).
; EXPECTED RESULT: halts
; EXPECTED RESULT: mem f = 120
; EXPECTED RESULT: mem rfact = 720
; EXPECTED RESULT: A = 720
; 5! with a loop
        ldc 1
        ldc f
        stnl 0          ; f = 1
        ldc 5
        ldc n
        stnl 0          ; n = 5
loop:   ldc n
        ldnl 0
        brz part2       ; while (n != 0)
        ldc f
        ldnl 0
        ldc n
        ldnl 0          ; B = f, A = n
        mul             ; A = f * n
        ldc f
        stnl 0          ; f = f * n
        ldc n
        ldnl 0
        adc -1
        ldc n
        stnl 0          ; n--
        br loop
; 6! by recursion
part2:  ldc 6
        call fact       ; A = fact(6)
        ldc rfact
        stnl 0          ; rfact = A
        ldc rfact
        ldnl 0          ; leave the answer in A as well
        HALT
; fact(n): A = return address, B = n
; frame: 0 = return address, 1 = n
fact:   adj -2
        stl 0           ; save the return address; A = n
        stl 1           ; save n
        brz base        ; fact(0) = 1
        ldl 1
        adc -1
        call fact       ; A = fact(n - 1)
        ldl 1           ; B = fact(n - 1), A = n
        mul             ; A = n * fact(n - 1)
        ldl 0           ; B = result, A = return address
        adj 2
        return
base:   ldc 1
        ldl 0           ; B = 1, A = return address
        adj 2
        return
f:      data 0
n:      data 0
rfact:  data 0
