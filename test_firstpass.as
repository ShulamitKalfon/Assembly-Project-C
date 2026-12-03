.entry LENGTH
.extern EXTSYMBOL

mcro MAININIT
    add $1, $2, $3
    sub $4, $5, $6
mcroend

MAIN:   
		MAININIT
           
LOOP:      jmp EXTSYMBOL
           add $1, $2, $3
           subi $4, 5, $5
           
END:       hlt

STR:       .asciz "hello world"
LENGTH:    .dw 6, -9, 15, 0
DATAARR:   .db 100
