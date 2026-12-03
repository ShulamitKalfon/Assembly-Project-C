; File: invalid_dangerous_test.as
; This file is syntactically perfect and has
;NO pre-assembler or first-pass errors.
; It will pass run_first_pass with 100% success,
;triggering ONLY second-pass errors.

; 1. Contradictory definition: Symbol is
;defined as both .extern and .entry [11]
.entry CONFLICT_SYM
.extern CONFLICT_SYM

; 2. Symbol declared as .entry but never
;defined anywhere in the file [11]
.entry MISSING_ENTRY_LABEL

; 3. Attempt to branch (beq) to an
;external label is prohibited [13]
.extern EXTDEST
beq $1, $2, EXTDEST

; 4. Using an undefined label in a jump operand 
;(syntactically valid in pass 1 for forward-ref) [12]
jmp NEVERDEFINEDLABEL

hlt
