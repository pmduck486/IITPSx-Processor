; test04 - Specification test4: the IITPSx mul and div instructions
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: header and EXPECT lines are my own work, the program
;              text is from the project spec (test4.asm).
; mul and div: 6 * 7 = 42, 42 / 2 = 21.
; EXPECTED RESULT: halts
; EXPECTED RESULT: A = 21
; EXPECTED RESULT: B = 42
; test4.asm
; Test IITPSx mul and div
ldc 6
ldc 7
mul ; A = 42
ldc 2
div ; A = 21
HALT
