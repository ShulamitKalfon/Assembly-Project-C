; File: invalid_test.as
; Test file containing various syntax, range, label, and macro errors

; 1. Macro name is a reserved word
mcro MAT
    sub $1, $2, $3
mcroend

; 2. Label longer than 31 characters
THIS_LABEL_NAME_IS_FAR_TOO_LONG_FOR_THE_ASSEMBLER_LIMIT: add $1, $2, $3

; 3. Label starting with a digit
1LABEL: move $1, $2

; 4. Reserved word used as label
sub: or $1, $2, $3

; 5. Unknown instruction name
invalidop $1, $2, $3

; 6. Wrong number of operands
add $1, $2

; 7. Missing comma between operands
addi $1 50 $2

; 8. Consecutive double commas
sub $1,, $2, $3

; 9. Illegal comma right after opcode
add ,$1, $2, $3

; 10. Trailing comma at end of line
move $1, $2,

; 11. Data overflow in .db (128 exceeds signed 8-bit range [-128..127])
.db 128

; 12. Register index out of range (greater than $31)
lw $35, 0, $1

; 13. Illegal symbol defined as both .entry and .extern
.entry CONFLICT_SYMBOL
.extern CONFLICT_SYMBOL

; 14. Line length exceeding 80 characters limit
VERY_LONG_LINE_LABEL_TEST: addi $1, 100, $2 
; This comment makes the total line length exceed eighty characters limit easily

hlt
