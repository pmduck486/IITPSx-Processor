; test13 - Edge cases 1: arithmetic at the limits
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: my own work for the CS2102 mini project.
; arithmetic edge cases: shifts, -17/5, 32 bit wrap of mul,
; biggest 24 bit constant, negative sub.
; EXPECTED RESULT: halts
; EXPECTED RESULT: mem res = 48 -4 -3 -727379968 16777214 -8
        ldc 3
        ldc 4
        shl             ; 3 << 4 = 48
        ldc res
        stnl 0
        ldc -16
        ldc 2
        shr             ; -16 >> 2 = -4
        ldc res
        stnl 1
        ldc -17
        ldc 5
        div             ; -17 / 5 = -3
        ldc res
        stnl 2
        ldc 1000000
        ldc 1000000
        mul             ; 10^12 wraps to -727379968
        ldc res
        stnl 3
        ldc 0x7FFFFF
        adc 0x7FFFFF    ; 8388607 + 8388607 = 16777214
        ldc res
        stnl 4
        ldc -5
        ldc 3
        sub             ; -5 - 3 = -8
        ldc res
        stnl 5
        HALT
res:    data 0
        data 0
        data 0
        data 0
        data 0
        data 0
