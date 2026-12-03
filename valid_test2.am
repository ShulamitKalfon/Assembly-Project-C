; File: valid_test2.as
; Second valid assembly file for multi-file processing tests

.entry STARTLABEL
.extern EXTFUNC

STARTLABEL: move $4, $5
             mvhi $8,  	$30
             mvlo $9, $0

             bne $1, $2, NEXT
             blt $3, $4, NEXT
             bgt $5, $6, NEXT

NEXT:        call EXTFUNC
             
ARRAY:       .db 1, 2, 3, 4, 5
MSG:         .asciz "Assembly Language Systems Lab"

             hlt
