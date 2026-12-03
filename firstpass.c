/***********************************************************************************************
* Filename: firstpass.c
* Description: Implementation of the first pass of the assembler translation pipeline.
*
* The main purpose of this file is to execute the initial pass over the macro-expanded 
* assembly source file (.am). It processes the code line-by-line to track and update the 
* Instruction Counter (IC) and Data Counter (DC), build and populate the symbol table 
* with code, data, and external labels, and encode numerical and string data directives 
* (.db, .dh, .dw, .asciz) directly into the data memory image. At the end of the pass, 
* if no errors occurred, it relocates all accumulated data addresses to position the 
* data segment directly after the code segment in memory.
*
* Key Functions Implemented:
* - run_first_pass: The orchestrator of the first pass. Parses lines, filters comments and whitespaces, 
*   validates label declarations, dispatches data directives and instruction processing, 
*   and updates overall data label offsets by ICF at the end of the pass.
*
* Dependencies and header files included:
* - <stdio.h>, <stdlib.h>, <string.h>, <ctype.h>: Standard C libraries for I/O and string parsing.
* - "globals.h": Main configurations, limits, shared structures, and global variables (IC, DC).
* - "utils.h": Standard parsing helpers (e.g., whitespace skipping, comma validation, cleanup).
* - "code_image.h": Interface for initializing and managing the instruction memory array.
* - "data_image.h": Dynamic linked-list interfaces for appending data segments and address relocation.
* - "firstpassfunc.h": Specialized validation helpers, token extraction, and statement parsers.
* - "symbol.h": Interfaces for adding symbols, searching duplicates, and relocating data labels.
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
#include "symbol.h"


/**
 * @brief Executes the first pass of the assembler on the expanded source file (.am).
 * 
 * Scans the pre-assembled input file line by line to build the symbol table, 
 * encode data directives into the data image, process external/entry declarations, 
 * and convert instructions into initial machine code words. Updates the 
 * Instruction Counter (IC) and Data Counter (DC), and relocates data addresses 
 * at the end of a successful pass.
 * 
 * @param am_file Pointer to the open pre-assembled source file (.am).
 * @param am_filename The name of the source file being processed.
 * @param macro_table Pointer to the head of the macro lookup table.
 * @param symbol_table Address of the pointer to the symbol table linked list.
 * @param data_head Address of the pointer to the data memory image linked list.
 * @return int 1 if the first pass finished successfully without errors, 0 otherwise.
 */
int run_first_pass(FILE *am_file, const char *am_filename, MacroNode *macro_table, SymbolNode **symbol_table, DataNode **data_head)
{
  char line[MAX_LINE_LEN];/* Primary line buffer reading input assembly text */
  char label_name[MAX_LINE_LEN];/* Buffer storing an extracted label name */
  char first_word[MAX_LINE_LEN];/* Buffer storing the first word extracted from a line */
  char *ptr;/* Scanning pointer traversing the current line buffer */
  char ext_symbol[MAX_LABEL_LEN];/* Buffer storing extracted symbol name for entry or extern directives */
  
  int num_line=0;/*line counter*/
  int error_found=0;/* Error flag tracking whether syntax or semantics errors occurred */
  int is_label=0;/* Flag indicating whether the current line starts with a valid label definition */
  int status;/* Status code return value from symbol table operations */
  
  SymbolNode *existing_symbol;/* Pointer used to check existing entries in the symbol table */
  DataDirectiveType dir_type;/* Enum representing the type of data directive detected on the line */
  
  /* Read input source line by line */
  while (fgets(line, sizeof(line), am_file) != NULL)
  {
    num_line++;
    is_label=0;
    ptr = line;
    
    if(white_char(&ptr))/*Advance the pointer to the first non-whitespace character*/
    {/*With the function returning 1, move on to the next line.*/
      continue;
    }
    if (*ptr == ';')/*If the entire line is a comment line (starts with ';'), we ignore it */
    {
      continue;
    }
    if (strchr(ptr, ';') != NULL)/* If the ';' character appears at the end of the line (and not within an asciz string), it is an error */
    {
      if (strstr(ptr, ".asciz") == NULL)/* Note: If you want to allow ';' within a .asciz string, check that the line is not .asciz */
      {
        printf("Error in file %s at line %d: Mid-line comment symbol ';' is invalid.\n", am_filename, num_line);
        error_found = 1;
        continue;
      }
    }
    get_first_word(ptr,first_word);/*Keep the first word in a line*/
    /* Process label declaration if present at the line start */
    if(check_colon(first_word))/*if its a label*/
    { 
      strncpy(label_name, first_word, strlen(first_word) - 1);
      label_name[strlen(first_word) - 1] = '\0';
      is_label=1;/*Declaration of Label Compliance*/
      /* Validate label name against language syntax rules and reserved keywords */
      if(!is_valid_label(label_name, &ptr, num_line, am_filename, macro_table, *symbol_table,1))
      {
        is_label=0;
        error_found =1;
        continue;
      }
      /* Advance scanning pointer past colon delimiter and trailing whitespaces */
      ptr = strchr(ptr, ':');
      if(ptr!=NULL)
      {
        ptr++;
        skip_whitespaces(&ptr);
      }
    }
    /* Identify data directives (.db, .dh, .dw, .asciz) */
    dir_type = get_data_directive_type(ptr);/*Check if this is a data prompt*/
    if (dir_type != DIR_NONE)
    {
      if(is_label)
      {/*Add the label to the symbol table only if the label does not exist*/
        status = add_symbol(symbol_table, label_name, DC, TYPE_DATA);
        if(status==-1)/* Memory allocation error - execution must be stopped */
        {
          error_found = 1;
          return 0;
        }
        else if(status ==0)/* Duplicate symbol error */
        {
          printf("Error in file %s at line %d: Symbol '%s' is already defined.\n", am_filename, num_line, label_name);
          error_found = 1;
        }
      }
      
      switch (dir_type)/*Encoding the data in the data memory image and updating the DC*/
      {
        case DIR_DB:
          skip_whitespaces(&ptr);
          ptr += strlen(".db");/*Jump beyond ".db"*/
          process_data_directive(data_head,&ptr, &error_found,num_line,am_filename,1);
          break;/*Handling byte storage (8-bit)*/
        case DIR_DH:
          skip_whitespaces(&ptr);
          ptr += strlen(".dh");/*Jump beyond ".dh"*/
          process_data_directive(data_head,&ptr, &error_found,num_line,am_filename,2);
          break;/*Handling half-word (16-bit) storage*/
        case DIR_DW:
          skip_whitespaces(&ptr);
          ptr += strlen(".dw");/*Jump beyond ".dw"*/
          process_data_directive(data_head,&ptr, &error_found,num_line,am_filename,4);
          break;/*Handling whole word storage (32 bits)*/
        case DIR_ASCIZ:
          skip_whitespaces(&ptr);
          ptr += strlen(".asciz");/*Jump beyond ".asciz"*/
          process_asciz_directive(data_head,&ptr, &error_found, num_line, am_filename, 1);
          break;/*Handling string storage*/
        case DIR_NONE:/*The line is not a data prompt*/
          break;
        default:
          break;
      }
    }
    /* Process attribute directives (.extern / .entry) */
    else if(check_extern_or_entry(ptr))
    {
      if(is_label)
      {
        printf( "Warning in file %s at line %d: Label before directive is ignored.\n", am_filename, num_line);
      }
      if (is_directive(ptr, ".entry"))/*Checking if there is a valid prompt word in a line*/
      {
        ptr += 6;/*Skipping the word ".entry:*/
        if(!extract_operand(&ptr, ext_symbol))
        {
          printf( "Error in file %s at line %d: Missing parameters in the command line\n", am_filename, num_line);
          error_found = 1;
        }
        else
        {
          if (check_extra_char(ptr))/*Checking for unnecessary characters and printing an error if necessary*/
          {
            printf( "Error in file %s at line %d: Extraneous text after entry symbol\n", am_filename, num_line);
            error_found = 1;
          }
        }
        continue;
      }  
      /* Handle .extern directive */
      else if (is_directive(ptr, ".extern"))
      {
        ptr += 7;/*Skipping the word ".extern"*/
        if(!extract_operand(&ptr, ext_symbol))
        {
          printf( "Error in file %s at line %d: Missing parameters in the command line\n", am_filename, num_line);
          error_found = 1;
        }
        else
        {
          if (check_extra_char(ptr))/*Check if there are extra characters until the end of the line */
          {
            printf( "Error in file %s at line %d: Extraneous text after external symbol\n", am_filename, num_line);
            error_found = 1;
          }
          else
          {
            /* Check if the symbol already exists in the symbol table */
            existing_symbol = find_symbol(*symbol_table, ext_symbol);
            if (existing_symbol != NULL)
            {
              /* If it's already defined as EXTERNAL, ignore the duplicate declaration */
              if (existing_symbol->type == TYPE_EXTERNAL)
              {
                continue;
              }
            }
            /* Register external symbol into symbol table */
            status=add_symbol(symbol_table, ext_symbol, 0, TYPE_EXTERNAL);
            if(status==-1)/* Memory allocation error - execution must be stopped */
            {
              error_found = 1;
              return 0;
            }
            if (status == 0)/* Redefinition error */
            {
              printf("Error in file %s at line %d: External symbol '%s' is already defined.\n", am_filename, num_line, ext_symbol);
              error_found = 1;
            }
          }
        }  
      }     
    }
    /* Process machine instructions */
    else
    {
      if(is_label)
      {/*Add the label to the symbol table only if the label does not exist*/
        status = add_symbol(symbol_table, label_name, IC, TYPE_CODE);
        if(status==-1)/* Memory allocation error - execution must be stopped */
        {
          error_found = 1;
          free_data_image(*data_head);
          return 0;
        }
        else if(status ==0)/* Duplicate symbol error */
        {
          printf("Error in file %s at line %d: Symbol '%s' is already defined.\n", am_filename, num_line, label_name);
          error_found = 1;
          continue;
        }
      }
      /* Parse opcode, operands, and generate machine code word */
      process_instruction(&ptr, &error_found,num_line, am_filename,  macro_table,*symbol_table);
    }
  }/*end while*/
  
  if(!error_found)
  {
    update_data_symbols_address(*symbol_table, IC);/* Update the addresses of DATA labels in the symbol table */
    relocate_data_image(*data_head,IC);/*Updating the addresses in the data image itself */
    return 1;
  }
  else
  {
    free_data_image(*data_head);
    *data_head=NULL;
    return 0;
  }  
}


    
