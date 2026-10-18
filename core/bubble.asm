; bubble.asm - bubble sort for the IITPSx processor
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: my own work for the CS2102 mini project.
;
; main calls sort twice. call: push the count, A = array address,
; call sort, then adj 1.
; sort: n = count - 1; while n > 0 { swap each pair that is out of
; order; n-- }  (ascending)
; EXPECTED RESULT: halts
; EXPECTED RESULT: mem array = -12 -4 0 1 3 7 7 15 23 100
; EXPECTED RESULT: mem array2 = 1 2 3 4 5

; main
        ldc 0x1000
        a2sp            ; SP = 0x1000
        adj -1          ; room for the argument
        ldc count
        ldnl 0
        stl 0           ; push count
        ldc array
        call sort       ; sort(array, count)
        ldc count2
        ldnl 0
        stl 0           ; push count2
        ldc array2
        call sort       ; sort(array2, count2)
        adj 1
        HALT

; sort, frame (6 words):
; 0 ret, 1 array, 2 n, 3 k, 4 p, 5 t, 6 count (from caller)
sort:   adj -6
        stl 0           ; return address
        stl 1           ; array address
        ldl 6
        adc -1
        stl 2           ; n = count - 1
outer:  ldl 2
        brz done        ; sorted
        brlz done       ; empty array
        ldl 1
        stl 4           ; p = array
        ldl 2
        stl 3           ; k = n
inner:  ldl 3
        brz endpass
        ldl 4
        ldnl 1          ; A = p[1]
        ldl 4
        ldnl 0          ; B = p[1], A = p[0]
        sub             ; A = p[1] - p[0]
        brlz swap       ; wrong order
        br next
swap:   ldl 4
        ldnl 0
        stl 5           ; t = p[0]
        ldl 4
        ldnl 1
        ldl 4
        stnl 0          ; p[0] = p[1]
        ldl 5
        ldl 4
        stnl 1          ; p[1] = t
next:   ldl 4
        adc 1
        stl 4           ; p++
        ldl 3
        adc -1
        stl 3           ; k--
        br inner
endpass: ldl 2
        adc -1
        stl 2           ; n--
        br outer
done:   ldl 0           ; A = return address
        adj 6
        return

; data
count:  data 10
array:  data 23
        data -4
        data 7
        data 0
        data 15
        data 7
        data -12
        data 100
        data 3
        data 1
count2: data 5
array2: data 5
        data 4
        data 3
        data 2
        data 1
