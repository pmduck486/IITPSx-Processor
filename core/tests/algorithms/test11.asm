; test11 - Greatest common divisor by Euclid's algorithm
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: my own work for the CS2102 mini project.
; gcd(1071, 462) = 21 by Euclid, a mod b = a - (a/b)*b.
; EXPECTED RESULT: halts
; EXPECTED RESULT: mem gcd = 21
; EXPECTED RESULT: A = 21
        ldc 0x1000
        a2sp
        adj -3
        ldc 1071
        stl 0           ; a = 1071
        ldc 462
        stl 1           ; b = 462
loop:   ldl 1
        brz done        ; while (b != 0)
        ldl 0
        ldl 1           ; B = a, A = b
        div             ; A = a / b
        ldl 1           ; B = a / b, A = b
        mul             ; A = (a / b) * b
        stl 2
        ldl 0
        ldl 2           ; B = a, A = (a / b) * b
        sub             ; A = a mod b
        stl 2           ; t = a mod b
        ldl 1
        stl 0           ; a = b
        ldl 2
        stl 1           ; b = t
        br loop
done:   ldl 0
        ldc gcd
        stnl 0          ; gcd = a
        ldl 0
        adj 3
        HALT
gcd:    data 0
