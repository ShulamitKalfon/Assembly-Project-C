; File: valid_test1.as
; Demonstration of macros, instruction types (R, I, J)
; directives, and whitespaces handling

mcro MYADDMACRO
    add $3, $4, $5
    sub $6, $7, $8
mcroend

.entry MAIN
.extern EXTERNALLABEL

MAIN:    add $1, $2, $3
         MYADDMACRO

         ; Testing I-type arithmetic & memory
         addi $1, -50, $2
         lw $10, 4, $11
         sb $12, 0, $13
         
         ; Testing I-type branching
         beq $1, $2, LOOP
         
LOOP:    
         jmp EXTERNALLABEL
         la MAIN
         call MAIN
         
         ; Data directives (signed byte, half-word, word)
DATA1:   .db -128, 127, 0
DATA2:   .dh -32768, 32767
DATA3:   .dw -2147483648, 2147483647
STR:     .asciz "Hello, World!"

         hlt
