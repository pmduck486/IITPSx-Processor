; test12 - Binary search in a sorted array (found and not found)
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: my own work for the CS2102 mini project.
; binary search procedure called twice: 23 at index 5,
; 40 not found (-1).
; EXPECTED RESULT: halts
; EXPECTED RESULT: mem index1 = 5 -1
; EXPECTED RESULT: A = -1
        ldc 0x1000
        a2sp
        ldc 23
        call search     ; A = index of 23
        ldc index1
        stnl 0
        ldc 40
        call search     ; A = -1, not found
        ldc index2
        stnl 0
        ldc index2
        ldnl 0          ; leave the second answer in A
        HALT
; search(key): A = return address, B = key
; returns the index in A, or -1
; frame: 0 ret, 1 key, 2 lo, 3 hi, 4 mid
search: adj -5
        stl 0           ; save return address
        stl 1           ; save key
        ldc 0
        stl 2           ; lo = 0
        ldc n
        ldnl 0
        adc -1
        stl 3           ; hi = n - 1
loop:   ldl 3
        ldl 2           ; B = hi, A = lo
        sub             ; A = hi - lo
        brlz notfound   ; lo > hi: the key is not there
        ldl 2
        ldl 3
        add             ; A = lo + hi
        ldc 1
        shr             ; A = (lo + hi) >> 1
        stl 4           ; mid
        ldl 4
        ldc arr         ; B = mid, A = arr
        add             ; A = arr + mid
        ldnl 0          ; A = arr[mid]
        ldl 1           ; B = arr[mid], A = key
        sub             ; A = arr[mid] - key
        brz found
        brlz goright    ; go right
        ldl 4
        adc -1
        stl 3           ; hi = mid - 1
        br loop
goright: ldl 4
        adc 1
        stl 2           ; lo = mid + 1
        br loop
found:  ldl 4           ; A = mid
        br leave
notfound: ldc -1        ; A = -1
leave:  ldl 0           ; B = answer, A = return address
        adj 5
        return
n:      data 10
arr:    data 2
        data 5
        data 8
        data 12
        data 16
        data 23
        data 38
        data 56
        data 72
        data 91
index1: data 0
index2: data 0
