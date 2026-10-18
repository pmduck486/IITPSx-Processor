; test03 - Specification test3: the SET pseudo-instruction
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: header and EXPECT lines are my own work, the program
;              text is from the project spec (test3.asm).
; SET, with a forward reference. no HALT, so emu runs off the end
; after A = 75 + 66 = 141.
; EXPECTED RESULT: assembles
; EXPECTED RESULT: runtime-error outside the program
; EXPECTED RESULT: A = 141
; test3.asm
; Test SET
val: SET 75
ldc     val
adc     val2
val2: SET 66
