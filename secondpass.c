/***********************************************************************************************
* Filename: secondpass.c
* Description: Implementation of the second pass of the assembler translation pipeline.
*
* The main purpose of this file is to orchestrate and run the second pass over the macro-expanded
* assembly source file (.am). It processes the file line-by-line to complete machine code word
* encoding for instructions containing symbolic label operands (such as branch offsets or absolute 
* jump destinations), marks symbols declared in .entry directives within the symbol table, 
* and dispatches output file generation if no syntactic or reference errors were found.
*
* Key Functions Implemented:
* - run_second_pass: Traverses the expanded assembly file (.am), updates the Instruction Counter (IC), 
*   verifies that entry labels are legally defined, resolves unresolved label addresses, completing 
*   machine code images, and manages memory cleanup and output generation.
*
* Dependencies and header files included:
* - <stdio.h>, <stdlib.h>, <string.h>, <ctype.h>: Standard C libraries.
* - "globals.h": Core configurations, structure declarations, and memory-image limits.
* - "utils.h": General-purpose parsing, whitespace, and memory release helpers.
* - "code_image.h": Operations to retrieve, update, and manage compiled instruction words.
* - "data_image.h": Structures and linked list representations of the compiled data segment.
* - "firstpassfunc.h": Shared parsing utilities utilized across both passes (such as colon check and token extraction).
* - "secondpass.h": Interface mapping the public functions implemented in this file.
* - "secondpassfunc.h": Specialized helpers for second-pass parsing and file writing (.ob, .ext, .ent).
* - "symbol.h": Interface for looking up and updating label properties in the completed symbol table.
***********************************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "globals.h"
#include "utils.h"
#include "code_image.h"
#include "data_image.h"
#include "firstpassfunc.h"
#include "secondpass.h"
#include "secondpassfunc.h"
#include "symbol.h"

/**
 * @brief Executes the second pass of the assembler to complete binary translation.
 * 
 * Scans the source file (.am) a second time to complete the encoding of operand 
 * fields that depend on symbol addresses (e.g., branch offsets and jump labels). 
 * Handles '.entry' directives by marking corresponding symbols in the symbol table,
 * tracks external references, and if no errors occur, triggers output file generation.
 * 
 * @param am_file Pointer to the open pre-assembled file (.am).
 * @param am_filename The name of the source file being processed.
 * @param macro_table Pointer to the head of the macro lookup table.
 * @param symbol_table Address of the pointer to the symbol table.
 * @param data_head Address of the pointer to the dynamic data memory image.
 * @param code_image Array storing the encoded machine words for instructions.
 * @param ext_list Address of the pointer to the list tracking external references.
 * @return int 1 on complete success (and files generated), 0 if errors were encountered.
 */
int run_second_pass(FILE *am_file, const char *am_filename, MacroNode *macro_table, SymbolNode **symbol_table, DataNode **data_head, MachineWord *code_image, ExtNode **ext_list)
{
  int error_found=0;/* Error flag indicating whether any validation or encoding errors occurred during the pass */
  int num_line=0;/*line counter*/
  int ic_size;/* Calculated total size in bytes of the instruction code section */
  int dc_size;/* Calculated total size in bytes of the data section */
  char base_filename[MAX_LINE_LEN];/* Buffer storing the root base filename without extension */
  char line[MAX_LINE_LEN];/* Primary line buffer reading input assembly text */
  char first_word[MAX_LINE_LEN];/* Buffer storing the first word extracted from a line */
  char *ptr;/* Scanning pointer traversing the current line buffer */
  char label_name[MAX_LABEL_LEN];/* Buffer storing target label name from directive or instruction */

  SymbolNode *symbol;/* Pointer to a retrieved symbol node from the symbol table */
  char inst_name[MAX_LINE_LEN];/* Buffer storing the extracted assembly instruction mnemonic */
  char label_to_encode[MAX_LABEL_LEN] = {0};/* Buffer storing the label operand requiring address resolution */
  int is_branch = 0;/* Flag indicating if an instruction is a branch needing relative distance calculation */
  int needs_second_pass = 0;/* Flag indicating if an instruction requires second pass address completion */
  
  IC=START_ADDRESS;/* Step 1: Initialize Instruction Counter (IC) to initial memory load address */
  /* Read input pre-assembled source file line-by-line */
  while (fgets(line, sizeof(line), am_file) != NULL)/*1*/
  {
    num_line++;
    ptr=line;
    if(white_char(&ptr))/*2-Advance the pointer to the first non-whitespace character*/
    {/*With the function returning 1, move on to the next line.*/
      continue;
    }
    get_first_word(ptr,first_word);/*Keep the first word in a line*/
    /*Handle label declaration prefix if present at line start */
    if(strchr(first_word,':'))/*3*/
    {
      ptr+= strlen(first_word);
      if(white_char(&ptr))/*2-Advance the pointer to the first non-whitespace character*/
      {/*With the function returning 1, move on to the next line.*/
        continue;
      }
      get_first_word(ptr, first_word);/* Extract the instruction name that comes after the label */
    }
    /*Ignore data directives and extern declarations during the second pass */
    if (strcmp(first_word, ".dh") == 0||strcmp(first_word, ".db") == 0||strcmp(first_word, ".dw") == 0||strcmp(first_word, ".asciz") == 0|| strcmp(first_word, ".extern") == 0)/* 4-If this is a prompt*/
    {
      continue;
    }
    if(strcmp(first_word, ".entry") == 0)/*5 - If this is a .entry landing*/
    {
      ptr+=strlen(first_word);/*Skipping the word ".entry"*/
      skip_whitespaces(&ptr);/*Skipping spaces*/
      get_first_word(ptr,label_name);/*Keep the operand in label_name*/
      symbol=find_symbol(*symbol_table,label_name);
      if(symbol==NULL)/*6 - If no label is found in the symbol table, prints an error.*/
      {
        printf("Error in file %s at line %d: Symbol '%s' used in .entry was not defined.\n", am_filename, num_line, label_name);
        error_found = 1;
      }
      /* Validate that symbol is not declared as external */
      else if (symbol->type == TYPE_EXTERNAL)
      {
        printf("Error in file %s at line %d: Symbol '%s' cannot be both .extern and .entry.\n", am_filename, num_line, label_name);
        error_found = 1;
      }
      else
      {
        symbol->is_entry=1;/*Add the entry attribute to the attributes of the symbol that appears as the animal's individual in the symbol table.*/
      }
      continue;
    }
    if (strcmp(first_word, "hlt") == 0)/*If this is an hlt command that does not accept operands*/
    {
        IC += 4;/* Advance instruction counter by word size */
        continue;
    }
    else/*7 - Process operational machine instructions */
    {
      skip_whitespaces(&ptr);
      strcpy(inst_name, first_word);/* Extract the instruction name */
      /* Check if instruction contains label operands requiring address resolution */
      needs_second_pass = parse_instruction_for_second_pass(ptr, inst_name, label_to_encode, &is_branch);
      if (needs_second_pass)
      {/* The correct call to the coding completion function */
        if (!complete_instruction_encoding( IC, label_to_encode, is_branch, *symbol_table, ext_list, num_line,am_filename ))
        {/*8 Coding completion + updating the external list */
            error_found = 1;
        }
      }
      IC+=4;/* Advance the IC by 4 bytes for each machine instruction on the second pass */
    }
  }/*end while*/
  if(error_found)/* 9 - Stop if errors are found */
  {
    free_data_image(*data_head);
    *data_head=NULL;
    return 0;
  }
  /* 10 build output files*/
  /*Calculate section sizes and generate output assembler files */
  ic_size = IC - START_ADDRESS;
  dc_size = DC;
  /* Derive base output filename by stripping the ".am" extension */
  strcpy(base_filename, am_filename);/*Copies the file name.*/
  base_filename[strlen(am_filename) - 3]='\0';/*Creating an output file name with*/
  if (!build_output_files(base_filename, code_image, ic_size, *data_head, dc_size, *symbol_table, *ext_list))
  {
    printf("Error: Failed to create output files for %s\n", base_filename);
    return 0;
  }
  else
  {
    printf("Successfully generated output files for %s\n", base_filename);
  }
  return 1;/* Second pass completed successfully */
}/*end program*/
