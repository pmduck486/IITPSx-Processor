; test08 - Mean, variance and standard deviation (integer arithmetic)
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: my own work for the CS2102 mini project.
; mean, variance, std dev of 2 4 4 4 5 5 7 9 -> 5, 4, 2.
; integer sqrt by trying r = 1, 2, ...
; EXPECTED RESULT: halts
; EXPECTED RESULT: mem mean = 5 4 2
        ldc 0x1000
        a2sp
        adj -6
; sum, then mean
        ldc 0
        stl 0           ; sum = 0
        ldc arr
        stl 1           ; p = arr
        ldc n
        ldnl 0
        stl 2           ; k = n
sumloop: ldl 2
        brz sumdone
        ldl 0
        ldl 1           ; B = sum, A = p
        ldnl 0          ; A = *p
        add
        stl 0           ; sum += *p
        ldl 1
        adc 1
        stl 1           ; p++
        ldl 2
        adc -1
        stl 2           ; k--
        br sumloop
sumdone: ldl 0
        ldc n
        ldnl 0          ; B = sum, A = n
        div
        stl 3           ; mean = sum / n
; sum of (x - mean)^2, then variance
        ldc 0
        stl 4           ; ssq = 0
        ldc arr
        stl 1           ; p = arr
        ldc n
        ldnl 0
        stl 2           ; k = n
sqloop: ldl 2
        brz sqdone
        ldl 1
        ldnl 0          ; A = *p
        ldl 3           ; B = *p, A = mean
        sub             ; A = d = *p - mean
        stl 5
        ldl 5
        ldl 5           ; B = d, A = d
        mul             ; A = d * d
        ldl 4           ; B = d * d, A = ssq
        add
        stl 4           ; ssq += d * d
        ldl 1
        adc 1
        stl 1           ; p++
        ldl 2
        adc -1
        stl 2           ; k--
        br sqloop
sqdone: ldl 4
        ldc n
        ldnl 0          ; B = ssq, A = n
        div             ; A = variance
        ldc variance
        stnl 0
; sqrt of variance
        ldc 0
        stl 5           ; r = 0
sqrtloop: ldl 5
        adc 1
        stl 0           ; slot 0 = r + 1
        ldl 0
        ldl 0
        mul             ; A = (r + 1)^2
        ldc variance
        ldnl 0          ; B = (r + 1)^2, A = variance
        sub             ; A = (r + 1)^2 - variance
        brz grow        ; (r+1)^2 == var
        brlz grow       ; (r+1)^2 < var
        br sqrtdone
grow:   ldl 0
        stl 5           ; r = r + 1
        br sqrtloop
sqrtdone: ldl 5
        ldc stddev
        stnl 0
        ldl 3
        ldc mean
        stnl 0
        adj 6
        HALT
n:      data 8
arr:    data 2
        data 4
        data 4
        data 4
        data 5
        data 5
        data 7
        data 9
mean:   data 0
variance: data 0
stddev: data 0
