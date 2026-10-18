; test01 - Specification test1: valid but nonsense program (warnings only)
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: header and EXPECT lines are my own work, the program
;              text is from the project spec (test1.asm).
; valid nonsense program: warnings only. br loop never ends,
; so emu stops it at the instruction limit.
; EXPECTED RESULT: assembles
; EXPECTED RESULT: asm-message label 'label' is defined but never used
; EXPECTED RESULT: asm-message 'br loop' branches to itself
; EXPECTED RESULT: runtime-error instruction limit
; test1.asm
label:	; an unused label
	ldc 0
	ldc -5
	ldc +5
loop: br loop ; an infinite loop
br next	;offset should be zero
next:
    	ldc loop ; load code address
	ldc var1 ; forward ref
var1: data 0 ; a variable
halt
