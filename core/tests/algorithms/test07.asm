; test07 - Computing a polynomial by Horner's rule
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: my own work for the CS2102 mini project.
; p(x) = 2x^3 - 3x^2 + 4x - 5 at x = 3 by Horner's rule = 34.
; EXPECTED RESULT: halts
; EXPECTED RESULT: mem value = 34
; EXPECTED RESULT: A = 34
        ldc 0x1000
        a2sp            ; SP = 4096
        adj -3          ; room for 3 locals
        ldc coef
        ldnl 0
        stl 0           ; result = coef[0]
        ldc coef
        adc 1
        stl 1           ; p = coef + 1
        ldc degree
        ldnl 0
        stl 2           ; k = degree
loop:   ldl 2
        brz done        ; while (k != 0)
        ldl 0
        ldc x
        ldnl 0          ; B = result, A = x
        mul             ; A = result * x
        ldl 1           ; B = result * x, A = p
        ldnl 0          ; A = *p
        add             ; A = result * x + *p
        stl 0
        ldl 1
        adc 1
        stl 1           ; p++
        ldl 2
        adc -1
        stl 2           ; k--
        br loop
done:   ldl 0
        ldc value
        stnl 0          ; value = result
        ldl 0           ; leave the result in A
        adj 3
        HALT
x:      data 3
degree: data 3
coef:   data 2
        data -3
        data 4
        data -5
value:  data 0
