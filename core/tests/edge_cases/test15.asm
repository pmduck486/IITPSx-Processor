; test15 - Edge cases 3: stack instructions and branches
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: my own work for the CS2102 mini project.
; stack instructions, branch offsets written as numbers, brlz.
; EXPECTED RESULT: halts
; EXPECTED RESULT: mem res = 4094 99 99 4096 5 7 -1
        ldc 0x1000
        a2sp            ; SP = 4096
        adj -2          ; SP = 4094
        sp2a            ; A = SP
        ldc res
        stnl 0          ; res[0] = 4094
        ldc 99
        stl 1           ; memory[SP + 1] = 99
        ldl 1           ; A = memory[SP + 1]
        ldc res
        stnl 1          ; res[1] = 99
        sp2a
        ldnl 1          ; same word via ldnl
        ldc res
        stnl 2          ; res[2] = 99
        adj 2
        sp2a
        ldc res
        stnl 3          ; res[3] = 4096
; branches
        ldc 5
        br 1            ; skip one word
        ldc 99          ; skipped
        ldc res
        stnl 4          ; res[4] = 5
        ldc 3
        brlz 1          ; 3 is not negative: not taken
        ldc 7
        ldc res
        stnl 5          ; res[5] = 7
        ldc -1
        brlz 1          ; taken
        ldc 99          ; skipped
        ldc res
        stnl 6          ; res[6] = -1
        HALT
res:    data 0
        data 0
        data 0
        data 0
        data 0
        data 0
        data 0
