; Multi-Macro Test Case

mcro first_m
    add $10, $11, $12
mcroend

mcro second_m
    lb $1, 0($2)
    sb $1, 0($3)
mcroend

mcro third_m
    jmp MAIN
mcroend

; Expanding macros in different order
;It should not print second_m because the macro
;call is made on a separate line without additional characters.
START:  second_m
        first_m
        third_m
        second_m
