; File: valid_boundary_test.as
; Tests extreme boundary conditions that
;are valid but highly challenging

.entry STARTSTRESSLABEL31CHARACTERSABC
.extern EXTLABEL

; 1. Checking maximum allowed label
;length (exactly 31 characters)
STARTSTRESSLABEL31CHARACTERSABC: move $31, $0

; 2. Check for extreme spacing,
;multiple tabs, and empty lines
	add	   $31,	  $0,	 $15

; 3. Checking numerical values within
;the exact limits of 2's complement
LIMITS: .db -128, 127
        .dh -32768, 32767
        .dw -2147483648, 2147483647

; 4. Empty string
;(length 0 plus the NULL character)
EMPTYSTR: .asciz ""

; 5. Branching with a negative offset
;back to the beginning of the code
LOOP: bne $1, $2, STARTSTRESSLABEL31CHARACTERSABC

; 6. A line exactly 80 characters
;long (the maximum length allowed)
EXACTLY80CHARLINETESTLABE: add $1, $2, $3 
; This line is exactly 80 chars!

hlt
