; test02 - Specification test2: every common assembly error
; Author : Pinakpani Mandal   Roll no: 2501CS56
; Declaration: header and EXPECT lines are my own work, the program
;              text is from the project spec (test2.asm).
; all 9 errors must be found, no .o is written.
; EXPECTED RESULT: assembly-error 9
; EXPECTED RESULT: asm-message duplicate label 'label'
; EXPECTED RESULT: asm-message undefined label 'nonesuch'
; EXPECTED RESULT: asm-message '08ge' is not a valid number
; EXPECTED RESULT: asm-message missing operand
; EXPECTED RESULT: asm-message unexpected operand '5'
; EXPECTED RESULT: asm-message unexpected text ', 6' after operand '5'
; EXPECTED RESULT: asm-message invalid label name '0def'
; EXPECTED RESULT: asm-message unknown mnemonic 'fibble'
; EXPECTED RESULT: asm-message unknown mnemonic '0def'
; test2.asm
; Test error handling
label:
label: ; duplicate label definiton
br nonesuch ; no such label
ldc 08ge ; not a number
ldc ; missing operand
add 5 ; unexpected operand
ldc 5, 6; extra on end of line
0def: ; bogus label name
fibble; bogus mnemonic
0def ; bogus mnemonic
