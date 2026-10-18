; test14 - Edge cases 2: SET constants, number formats and label forms
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: my own work for the CS2102 mini project.
; SET constants, octal / +sign / negative hex numbers, mixed case,
; label with no space, full 32 bit data.
; EXPECTED RESULT: halts
; EXPECTED RESULT: mem res = 14 255 -7 23 -16
; EXPECTED RESULT: mem vals = -1 -2147483648 2147483647 15 31
size:   SET 4
neg:    SET -7
        ldc size
        adc 10          ; 4 + 10 = 14
        ldc res
        stnl 0
        ldc mask        ; forward reference
        ldc res
        stnl 1          ; 255
        ldc neg
        ldc res
        stnl 2          ; -7
fmt:LDC 017             ; octal 017 = 15
        Adc +8          ; 23
        ldc res
        stnl 3
        ldc -0x10       ; negative hex = -16
        ldc res
        stnl 4
        br fmt2         ; offset 0
fmt2:   ldc fmt         ; uses fmt and vals
        ldc vals
        halt
mask:   SET 0xFF
vals:   data 0xFFFFFFFF ; -1
        data -2147483648
        data 2147483647
        data 017        ; 15
        data 0x1F       ; 31
res:    data 0
        data 0
        data 0
        data 0
        data 0
