; test09 - Median of an array: sort it, then take the middle element
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: my own work for the CS2102 mini project.
; bubble sort, then the middle element: median = 9.
; EXPECTED RESULT: halts
; EXPECTED RESULT: mem arr = 1 3 7 9 12 18 25
; EXPECTED RESULT: mem median = 9
        ldc len
        ldnl 0
        adc -1
        ldc n
        stnl 0          ; n = len - 1 passes
outer:  ldc n
        ldnl 0
        brz sorted
        ldc arr
        ldc p
        stnl 0          ; p = arr
        ldc n
        ldnl 0
        ldc k
        stnl 0          ; k = n compares
inner:  ldc k
        ldnl 0
        brz endinner
        ldc p
        ldnl 0
        ldnl 1          ; A = p[1]
        ldc p
        ldnl 0
        ldnl 0          ; B = p[1], A = p[0]
        sub             ; A = p[1] - p[0]
        brlz swap       ; p[1] < p[0]: out of order
        br next
swap:   ldc p
        ldnl 0
        ldnl 0
        ldc t
        stnl 0          ; t = p[0]
        ldc p
        ldnl 0
        ldnl 1
        ldc p
        ldnl 0
        stnl 0          ; p[0] = p[1]
        ldc t
        ldnl 0
        ldc p
        ldnl 0
        stnl 1          ; p[1] = t
next:   ldc p
        ldnl 0
        adc 1
        ldc p
        stnl 0          ; p++
        ldc k
        ldnl 0
        adc -1
        ldc k
        stnl 0          ; k--
        br inner
endinner:
        ldc n
        ldnl 0
        adc -1
        ldc n
        stnl 0          ; n--
        br outer
sorted: ldc len
        ldnl 0
        ldc 1
        shr             ; A = len >> 1 = 3
        ldc arr         ; B = 3, A = arr
        add             ; A = arr + 3
        ldnl 0          ; A = arr[3]
        ldc median
        stnl 0
        HALT
len:    data 7
arr:    data 12
        data 3
        data 9
        data 25
        data 7
        data 18
        data 1
median: data 0
n:      data 0
k:      data 0
p:      data 0
t:      data 0
