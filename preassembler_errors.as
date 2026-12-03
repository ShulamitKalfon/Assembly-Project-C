; Error Scenarios for Pre-Assembler

; 1. Reserved word as macro name (instruction)
mcro add
    move $1, $2
mcroend

; 2. Duplicate macro definition
mcro my_mcro
    add $1, $2, $3
mcroend

mcro my_mcro
    sub $1, $2, $3
mcroend

; 3. Extra text on mcro header line
mcro test_macro extra_junk_text
    hlt
mcroend

; 4. Extra text on mcroend line
mcro valid_name
    dec $2
	mcroend 

; 5. Line exceeding 80 characters limit
THIS_IS_A_VERY_LONG_LABEL_NAME_THAT_WILL_DEFINITELY_CAUSE_THE_LINE_TO_EXCEED_EIGHTY_CHARACTERS_LIMIT
