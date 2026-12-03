/***********************************************************************************************
* Filename: firstpassfunc.c
* Description: Implementation of the auxiliary functions, parsing logic, and syntactic 
* analysis for the first pass of the assembler.
*
* The main purpose of this file is to provide robust validation and processing functions 
* that analyze each line of assembly code during the first pass. This includes verifying label 
* syntax, processing and encoding static data directives (.db, .dh, .dw, .asciz) into the data 
* image, validating operands (registers and numbers), and constructing initial machine code words.
*
* Key Functions Implemented:
* - check_colon: Determines if a word is formatted as a label declaration (ends with a colon).
* - check_label_name: Validates syntactic and length constraints of a label string.
* - is_symbol_exists: Searches the symbol table to check if a label has already been defined.
* - add_symbol: Adds a newly defined symbol (code, data, or external) to the symbol table.
* - get_data_directive_type: Identifies the type of data directive (.db, .dh, .dw, .asciz).
* - process_data_directive: Parses, validates range, and encodes numerical values into the data image.
* - process_asciz_directive: Parses, validates printable characters, and encodes strings into the data image.
* - check_extern_or_entry & is_directive: Identify directive statements within the source line.
* - process_instruction: Dispatches instruction parsing based on type (R, I, J) and validates operands.
* - find_instruction: Searches for an instruction's opcode and attributes in the static instruction table.
* - extract_operand: Helper function to extract individual operands from the current line pointer.
* - is_valid_register: Validates if an operand is a legal register name ($0 to $31).
* - is_valid_number: Checks numerical bounds based on the target storage size (1, 2, or 4 bytes).
* - is_valid_label: Performs comprehensive checks to ensure an operand label is legally declared and formatted.
*
* Dependencies and header files included:
* - <stdio.h>, <stdlib.h>, <string.h>, <ctype.h>, <stdint.h>: Standard C library headers.
* - "globals.h": Core assembler configuration, global structures, and system constants.
* - "utils.h": Common utility functions (e.g., skipping whitespaces, extracting tokens).
* - "data_image.h": Linked list interface for managing and appending data segment memory bytes.
* - "code_image.h": Functions for initializing, building, and storing encoded machine words.
* - "firstpassfunc.h": Interface declarations and error macros for the functions in this file.
* - "symbol.h": Interface for searching and managing the assembler's symbol table.
***********************************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include "globals.h"
#include "utils.h"
#include "data_image.h"
#include "code_image.h"
#include "firstpassfunc.h"
#include "symbol.h"
#include "preassemblerfunc.h"

/*********************************************************************************
 * Function: check_colon
 * Description: Checks if a string represents a label definition (ends with ':').
 * Parameters:
 *    - first_word: The first token extracted from the input line.
 * Returns:
 *    - 1 if the token has a valid colon syntax, 0 otherwise.
 * Notes:
 *    - Validates that the colon is not at the start, has no space before it,
 *      and is followed by end-of-string or whitespace.
 *********************************************************************************/
int check_colon(const char first_word[])
{
  char *colon_ptr;/* Pointer to locate the position of the colon character inside the token */
  if (first_word == NULL||*first_word=='\0')/*Checking that this is not an empty label*/
    return 0;
  colon_ptr= strchr(first_word,':');/*Search for a colon in a label*/
  if (colon_ptr == NULL)/*If no colon is found, return 0.*/
    return 0;
  if (colon_ptr == first_word || isspace((unsigned char)*(colon_ptr - 1)))/*Check that there is no space before the colon and that it is not an empty label*/
    return 0;
  if (*(colon_ptr + 1) != '\0' && !isspace((unsigned char)*(colon_ptr + 1)))/*Checking if there is a space after the colon*/
    return 0;
  return 1;/* Colon syntax validation passed successfully */
}

/*********************************************************************************
 * Function: check_label_name
 * Description: Validates the syntax of a label candidate string.
 * Parameters:
 *    - ptr: Pointer to the label string in memory.
 *    - label_name: Output buffer to store the extracted label name.
 * Returns:
 *    - 0 if the label name is valid.
 *    - WRONG_FIRST_CHAR if it does not start with an alphabetic letter.
 *    - LONGER_LABEL if it exceeds MAX_LABEL_LEN - 1.
 *    - FOREIGN_CHAR if it contains non-alphanumeric characters.
 *********************************************************************************/
int check_label_name(char *ptr,char label_name[])
{
  int len=0;/* Character count tracking current label length */
  if (!isalpha((unsigned char)*ptr))/* Label must start with a letter */
    return WRONG_FIRST_CHAR;
  while (*ptr != ' ' && *ptr != '\t' && *ptr != '\n' && *ptr != '\0')/*As long as you don't vote for a white character*/
  {
    if(len >= MAX_LABEL_LEN-1)/*If the length of the label name is greater than 31, the function returns 1.*/
    {
      label_name[len] = '\0';/*Insert characters into an array that stores the label name*/
      return LONGER_LABEL;
    }   
    if(!isalnum((unsigned char)*ptr))/*The label name has foreign characters that are not numbers or letters.*/
    {
      label_name[len] = '\0';
      return FOREIGN_CHAR;
    }
    label_name[len] = *ptr;/*Insert characters into an array that stores the label name*/
    len++;/*Update label name length*/
    ptr++;
  }
  label_name[len] = '\0';/*Update at the end of a string terminator*/
  return 0;/*If the label name is valid, return 0.*/
}


/*********************************************************************************
 * Function: get_data_directive_type
 * Description: Identifies the specific data directive type from a string.
 * Parameters:
 *    - str: Pointer to the directive token.
 * Returns:
 *    - DataDirectiveType (DIR_DB, DIR_DH, DIR_DW, DIR_ASCIZ, or DIR_NONE).
 *********************************************************************************/
DataDirectiveType get_data_directive_type(const char *str)
{
  /* Validate input pointer before performing string checks */
  if (str == NULL)
  {
    return DIR_NONE;
  }
/*If there is a prompt word and it is without unnecessary characters*/
  if (is_directive(str, ".db")) return DIR_DB;
  if (is_directive(str, ".dh")) return DIR_DH;
  if (is_directive(str, ".dw")) return DIR_DW;
  if (is_directive(str, ".asciz")) return DIR_ASCIZ;
  return DIR_NONE;/* Return DIR_NONE if the string does not match any known data directive */
}

/*********************************************************************************
 * Function: process_data_directive
 * Description: Parses and encodes numeric data directives (.db, .dh, .dw).
 * Parameters:
 *    - data_head: Pointer to the head of the data image linked list.
 *    - ptr: Double pointer to the current scanning position in the line.
 *    - error_found: Output flag set to 1 if a syntax or range error occurs.
 *    - num_line: Current line number for error reporting.
 *    - am_filename: Source file name for error reporting.
 *    - byte_size: Number of bytes per numeric value (1 for db, 2 for dh, 4 for dw).
 * Notes:
 *    - Values are accumulated in a temporary array to ensure the line is error-free
 *      before altering DC or appending to the data image.
 *********************************************************************************/
void process_data_directive(DataNode **data_head,char **ptr, int *error_found, int num_line,const char *am_filename, int byte_size)
{
  char number[MAX_LINE_LEN];/* Temporary buffer to store extracted raw number string token */
  int expect_comma = 0;/* Flag tracking expected comma placement between consecutive numbers */
  long val;/* Long integer holding converted numeric value from string */
  char *end_ptr;/* Pointer used by strtol to mark the end of converted numeric text */
  
  long temp_values[MAX_LINE_LEN];/* Temporary array to store extracted values before validating the entire line */
  int val_count = 0;/* Counter tracking total number of valid parsed values in the current line */
  int local_dc_offset = 0;/* Offset tracking total memory size consumed by this directive line */
  int i;/* Loop index variable */
  
  /* Skip whitespace and check if any input values exist */
  if (white_char(ptr))/*If no data is received at the prompt, an error message is printed.*/
  {
    printf( "Error in file %s at line %d: Missing data values in directive\n",am_filename,num_line);
    *error_found = 1;
    return;
  }
  /* Check for invalid leading comma right after directive */
  if (**ptr == ',')
  {
    printf("Error in file %s at line %d: Extraneous comma before first value\n", am_filename, num_line);
    *error_found = 1;
    return;
  }
  /*Iterate through line until end of string or newline character */
  while (**ptr != '\0' && **ptr != '\n')
  {
    if (white_char(ptr))/* Check if remaining characters consist only of trailing whitespace */
    {
      break;
    }
    /* Prevent array overflow in temporary storage buffer */
    if (val_count >= MAX_LINE_LEN)
    {
      printf("Error in file %s at line %d: Too many data values in line\n", am_filename, num_line);
      *error_found = 1;
      return;
    }
    /* Extract the number token and validate its syntax and range */
    get_number(*ptr,number);
    if(is_valid_number(number,byte_size)==0)/*Checking if the operand is a number*/
    {
      printf( "Error in file %s at line %d: Invalid number received.\n", am_filename, num_line);/*Prints an error message.*/
      *error_found = 1;
      return;
    }
    if(is_valid_number(number,byte_size)==2)/*Checking whether the number received as an operand is valid*/
    {
      printf( "Error in file %s at line %d: The number exceeds the allocated memory range.\n", am_filename, num_line);/*Prints an error message.*/
      *error_found = 1;
      return;
    }
    /* Convert token to integer and advance pointer past the parsed number */
    val = strtol(*ptr, &end_ptr, 10);
    temp_values[val_count++] = val;
    local_dc_offset += byte_size;
    *ptr = end_ptr;
    /* Handle whitespace immediately following parsed number */
    if (white_char(ptr))
    {
      break;
    }
    if (**ptr == ',')/*Process separating comma syntax */
    {
      expect_comma=1;/* Comma expected following valid number */
      if (!handle_comma_syntax(ptr,&expect_comma,num_line,am_filename))/*If the comma is incorrect*/
      {
        *error_found = 1;
        return;
      }
      /* Check for illegal trailing comma at end of line */
      if (white_char(ptr))
      {
        printf( "Error in file %s at line %d: Extraneous comma at end of line\n",am_filename,num_line);
        *error_found = 1;
        return;
      }
    }
    else/* Trigger error if a comma missing between consecutive numbers */
    {
      printf( "Error in file %s at line %d: Missing comma between values\n", am_filename, num_line);
      *error_found = 1;
      return;
    } 
  }
  /* Commit values to the main data image only if the entire line is valid */
   for (i = 0; i < val_count; i++)
   {
      add_to_data_image(data_head, DC + (i * byte_size), (int)temp_values[i], byte_size);/* Save to data image */
   }
   DC += local_dc_offset;/* Advance the data counter */ 
}

/*********************************************************************************
 * Function: process_asciz_directive
 * Description: Parses and encodes string data directives (.asciz).
 * Parameters:
 *    - data_head: Pointer to the head of the data image linked list.
 *    - ptr: Double pointer to the current scanning position in the line.
 *    - error_found: Output flag set to 1 if a syntax error occurs.
 *    - num_line: Current line number for error reporting.
 *    - am_filename: Source file name for error reporting.
 *    - byte_size: Storage size per character (typically 1 byte).
 * Notes:
 *    - Ensures printable characters, validates double quotes, and appends a null
 *      terminator to the data image upon completion.
 *********************************************************************************/
void process_asciz_directive(DataNode **data_head,char **ptr, int *error_found, int num_line,const char *am_filename, int byte_size)
{
  char *start;/* Pointer marking the start of the string content (just after the opening quote) */
  char *end;/* Pointer marking the closing double quote position */
  char *p;/* Scanning pointer used to iterate through string characters */
  int local_error = 0;/* Local variable to detect errors in the current line only */
  if (white_char(ptr))/* If no string is received at the prompt, an error message is printed */
    {
      printf( "Error in file %s at line %d: Missing string in .asciz directive\n", am_filename, num_line);
      *error_found = 1;
      return;
    }
    if (**ptr != '"')/* Check for opening double quote */
    {
      printf( "Error in file %s at line %d: Missing opening quote in .asciz directive\n", am_filename, num_line);
      *error_found = 1;
      return;
    }
    start = *ptr + 1; /* Start of text within quotes */
    end =NULL; /* Find the closing quotation marks in a line */
    for (p = start; *p != '\0' && *p != '\n'; p++)/* Manually scan the line to find the last quotes */ 
    {
      if (*p == '"') 
      {
          end = p;/* Found closing quote */ 
          break;
      }
    }
    if (end == NULL)/* Trigger error if no matching closing quote was found on the line */
    {
      printf("Error in file %s at line %d: Missing closing quote in .asciz directive\n", am_filename, num_line);
      *error_found = 1;
      return;
    }
    /*Validate that all characters between quotes are printable ASCII */
    for (p = start; p < end; p++)
    {
      if (!isprint((unsigned char)*p)) 
      {
        printf("Error in file %s at line %d: Character (ASCII %d) is not printable\n", am_filename, num_line, (unsigned char)*p);
        local_error = 1;
      }
    }
    *ptr = end + 1;/* Advance the pointer to after the closing quotes */ 
    if (!white_char(ptr)) /*Check for extra characters after the closing quotes */
    {
      printf("Error in file %s at line %d: Extraneous text after string definition\n", am_filename, num_line);
      local_error = 1;
    }
    if (local_error)/* If an error is detected - stop and do not update the data image at all */
    {
      *error_found=1;
      return;
    }
    /*Insert validated ASCII characters into the data memory image */
    for (p = start; p < end; p++)
    {
      add_to_data_image(data_head, DC, (unsigned char)(*p), byte_size);
      DC += byte_size;
    }
    add_to_data_image(data_head, DC, 0, byte_size);/* Add the null terminator '\0' */
    DC += 1;
}


/*********************************************************************************
 * Function: check_extern_or_entry
 * Description: Checks if a statement begins with .extern or .entry.
 * Parameters:
 *    - ptr: Pointer to the line buffer.
 * Returns:
 *    - 1 if the statement is .extern or .entry, 0 otherwise.
 *********************************************************************************/
int check_extern_or_entry(const char *ptr)
{
  if (ptr == NULL)/*Validate input pointer to prevent null pointer dereferencing */
    return 0;
    
  /*Check if the string begins with either the .extern or .entry directive */
  if (is_directive(ptr, ".extern") || is_directive(ptr, ".entry"))
    return 1;/* Match found for external or entry symbol declaration */
  return 0;/* Neither directive was matched */
}

/*********************************************************************************
 * Function: is_directive
 * Description: Tests whether a line string matches a specific directive keyword.
 * Parameters:
 *    - ptr: Pointer to the line position.
 *    - directive: Expected directive string (e.g., ".db", ".extern").
 * Returns:
 *    - 1 if it matches exactly and is followed by whitespace/null, 0 otherwise.
 *********************************************************************************/
int is_directive(const char *ptr, const char *directive)
{
  size_t len = strlen(directive);/* Length of the directive string to compare against */
  
  /*Validate input pointers to prevent null pointer dereferencing */
  if (ptr == NULL || directive == NULL)
  {
    return 0;
  }
  /*Check if the beginning of the string matches the specified directive */
  if (strncmp(ptr, directive, len) == 0)
  {
    /*Ensure strict word boundary (must be followed by whitespace or string end) */
    if (ptr[len] == '\0' || isspace((unsigned char)ptr[len]))/*Checks what character appears immediately after the word we recognized.*/
    {
      return 1;/* Valid directive match confirmed */
    }
  }
  /* String does not start with the specified directive keyword */
  return 0;
}

/*********************************************************************************
 * Function: process_instruction
 * Description: Parses assembly instructions (R, I, J formats) and emits machine code.
 * Parameters:
 *    - ptr: Double pointer to current scanning position in the line.
 *    - error_found: Output flag set to 1 if syntax or operand errors occur.
 *    - num_line: Line number for error output.
 *    - am_filename: File name for error output.
 *    - macro_table: Pointer to macro table for symbol overlap validation.
 *    - symbol_table: Pointer to symbol table for lookup validation.
 * Notes:
 *    - Validates operand counts, syntax commas, register boundaries, and label semantics.
 *********************************************************************************/
void process_instruction(char **ptr, int *error_found, int num_line, const char *am_filename,MacroNode *macro_table,const SymbolNode *symbol_table)
{ 
  MachineWord word;/* Holds the encoded binary representation of the machine instruction word */
  int expect_comma = 0;/* Flag indicating whether a comma is expected before parsing the next token */
  
  /* Buffers for extracted command name and operand strings */
  char command_name[MAX_LINE_LEN]={0};/* Extracted instruction opcode name*/
  char first_operand[MAX_LINE_LEN]={0};/* First operand string buffer */
  char second_operand[MAX_LINE_LEN]={0};/* Second operand string buffer */
  char third_operand[MAX_LINE_LEN]={0};/* Third operand string buffer */
  
  /* Pointer to instruction metadata structure retrieved from the lookup table */
  const InstructionLookup *inst;
  if(white_char(ptr))/*Return early if the line consists entirely of whitespace */
  {
    return;
  }
  
  get_first_word(*ptr, command_name);/*Keeping the first word in a string*/
  inst = find_instruction(command_name);/*Searching for and saving the instruction*/
  if(inst==NULL)/*If no instruction word is found*/
  {
    printf( "Error in file %s at line %d: The command does not exist.\n", am_filename, num_line);/*Prints an error message.*/
    *error_found = 1;
    return;
  }
  
  /* Advance source pointer past command name and skip subsequent whitespace */
  *ptr+=strlen(command_name);
  skip_whitespaces(ptr);/* Skip spaces after the command name */
  
  /*Validate that no illegal comma precedes the first operand */
  if (!handle_comma_syntax(ptr, &expect_comma, num_line, am_filename))/*Checking that there is no comma before the first operand*/
  {
    *error_found = 1;
    return;
  }
  /* TYPE R INSTRUCTIONS: Register-Register operations*/
  if(inst->type == TYPE_R)
  {
    /* Extract and validate the first register operand */
    if (!extract_operand(ptr, first_operand))
    {
      printf( "Error in file %s at line %d: Missing first operand for R-type instruction\n", am_filename, num_line);/*Prints an error message.*/
      *error_found = 1;
      return;
    }
    if(!is_valid_register(first_operand))
    {
      printf( "Error in file %s at line %d: Register %s is invalid.\n", am_filename, num_line, first_operand);/*Prints an error message.*/
      *error_found = 1;
      return;
    }
    expect_comma = 1;/*If an operand is extracted, a comma is now expected.*/
    /* Check for comma before second operand */
    if (!handle_comma_syntax(ptr, &expect_comma, num_line, am_filename))/*Checking if a comma actually exists*/
    {
      *error_found = 1;
      return;
    }
    
    /* Extract and validate the second register operand */
    if (!extract_operand(ptr, second_operand))/*If operand is not successfully extracted*/
    {
      printf( "Error in file %s at line %d: Missing second operand for R-type instruction.\n", am_filename, num_line);
      *error_found = 1;
      return;
    }
    if(!is_valid_register(second_operand))
    {
      printf( "Error in file %s at line %d: Register %s is invalid.\n", am_filename, num_line, second_operand);/*Prints an error message.*/
      *error_found = 1;
      return;
    }
    
    /* Check if this R-instruction requires 3 operands (exclude 2-operand instructions: move, mvhi, mvlo) */
    if (strcmp(inst->name, "move") != 0 && strcmp(inst->name, "mvhi") != 0 && strcmp(inst->name, "mvlo") != 0)
    {
      expect_comma = 1;
      /* Check for comma before third operand */
      if (!handle_comma_syntax(ptr, &expect_comma, num_line, am_filename))
      {
        *error_found = 1;
        return;
      }
      /* Extract and validate the third register operand */
      if (!extract_operand(ptr, third_operand))
      {
        printf("Error in file %s at line %d: Missing third operand for R-type instruction.\n", am_filename, num_line);
        *error_found = 1;
        return;
      }
      if(!is_valid_register(third_operand))
      {
        printf( "Error in file %s at line %d: Register %s is invalid.\n", am_filename, num_line, third_operand);/*Prints an error message.*/
        *error_found = 1;
        return;
      }
    }
  }
  
  /* TYPE I INSTRUCTIONS: Immediate and Branch operations*/
  else if(inst->type==TYPE_I)/* I instructions take 3 operands: rs, rt/immed, target */
  {
    /* Extract first operand (always a register for I-type) */
    if (!extract_operand(ptr, first_operand))/*If operand is not successfully extracted*/
    {
      printf( "Error in file %s at line %d: Missing first operand for I-type instruction\n", am_filename, num_line);/*Prints an error message.*/
      *error_found = 1;
      return;
    }
    
    /* Branch instructions (beq, bne, blt, bgt): take reg, reg, label */
    if (strcmp(inst->name, "beq") == 0 || strcmp(inst->name, "bne") == 0 || strcmp(inst->name, "blt") == 0|| strcmp(inst->name, "bgt")==0)
    {
      if(!is_valid_register(first_operand))
      {
        printf( "Error in file %s at line %d: Register %s is invalid.\n", am_filename, num_line, first_operand);/*Prints an error message.*/
        *error_found = 1;
        return;
      }
      expect_comma = 1;
      /* Check for comma before second operand */
      if (!handle_comma_syntax(ptr, &expect_comma, num_line, am_filename))
      {
        *error_found = 1;
        return;
      }
      
      /* Extract second operand (register) */
      if (!extract_operand(ptr, second_operand))/* Extract source operand */
      {
        printf( "Error in file %s at line %d: Missing second operand for I-type instruction.\n", am_filename, num_line);
        *error_found = 1;
        return;
      }
      if(!is_valid_register(second_operand))
      {
        printf( "Error in file %s at line %d: Register %s is invalid.\n", am_filename, num_line, second_operand);/*Prints an error message.*/
        *error_found = 1;
        return;
      }
      expect_comma = 1;
      /* Check for comma before third operand */
      if (!handle_comma_syntax(ptr, &expect_comma, num_line, am_filename))
      {
        *error_found = 1;
        return;
      }
      /* Extract second operand (register) */
      if (!extract_operand(ptr, third_operand))
      {
        printf("Error in file %s at line %d: Missing third operand for I-type instruction.\n", am_filename, num_line);
        *error_found = 1;
        return;
      }
      if(!is_valid_label(third_operand,ptr,num_line, am_filename,macro_table,symbol_table,0))
      {
        *error_found = 1;
        return;
      } 
    }
    else/* Standard I-instructions (arithmetic/logic with immediate): take reg, immediate, reg */
    {
      if(!is_valid_register(first_operand))
      {
        printf( "Error in file %s at line %d: Register %s is invalid.\n", am_filename, num_line, first_operand);/*Prints an error message.*/
        *error_found = 1;
        return;
      }
      expect_comma = 1;
    /* Check for comma before second operand */
      if (!handle_comma_syntax(ptr, &expect_comma, num_line, am_filename))
      {
        *error_found = 1;
        return;
      }
      /* Extract second operand (16-bit numeric immediate value) */
      if (!extract_operand(ptr, second_operand))/* Extract source operand */
      {
        printf( "Error in file %s at line %d: Missing second operand for I-type instruction.\n", am_filename, num_line);
        *error_found = 1;
        return;
      }
      
      /* Validate 16-bit integer immediate bounds (2 bytes) */
      if(is_valid_number(second_operand,2)==0)
      {
        printf( "Error in file %s at line %d: Invalid number received.\n", am_filename, num_line);/*Prints an error message.*/
        *error_found = 1;
        return;
      }
      if(is_valid_number(second_operand,2)==2)
      {
        printf( "Error in file %s at line %d: The number exceeds the allocated memory range.\n", am_filename, num_line);/*Prints an error message.*/
        *error_found = 1;
        return;
      }
      expect_comma = 1;
    /* Check for comma before third operand */
      if (!handle_comma_syntax(ptr, &expect_comma, num_line, am_filename))
      {
        *error_found = 1;
        return;
      }
      
      /* Extract third operand (destination register) */
      if (!extract_operand(ptr, third_operand))/* Extract source operand */
      {
        printf( "Error in file %s at line %d: Missing third operand for I-type instruction.\n", am_filename, num_line);
        *error_found = 1;
        return;
      }
      if(!is_valid_register(third_operand))
      {
        printf( "Error in file %s at line %d: Register %s is invalid.\n", am_filename, num_line, third_operand);/*Prints an error message.*/
        *error_found = 1;
        return;
      }
    }
  }
  
  /* TYPE J INSTRUCTIONS: Jump and System call operations*/
  else if(inst->type==TYPE_J)
  {
    /* Special handling for 'hlt' instruction which accepts no operands */
    if (strcmp(inst->name, "hlt") == 0)
    {
      if(!white_char(ptr))/*If there are extra characters after the instruction word, prints an error message.*/
      {
        printf( "Error in file %s at line %d: Extraneous text after hlt command.\n", am_filename, num_line);
        *error_found = 1;
        return;
      }
    }
    /* Extract single target operand for J-type instructions */
    else if (!extract_operand(ptr, first_operand))/*If operand is not successfully extracted*/
    {
      printf( "Error in file %s at line %d: Missing first operand for J-type instruction\n", am_filename, num_line);/*Prints an error message.*/
      *error_found = 1;
      return;
    }
    /* Special handling for 'jmp' which accepts either a register ($) or a label */
    else if(strcmp(inst->name, "jmp") == 0)
    {
      if(first_operand[0]=='$')
      {
        if(!is_valid_register(first_operand))
        {
          printf( "Error in file %s at line %d: Register %s is invalid.\n", am_filename, num_line, first_operand);/*Prints an error message.*/
          *error_found = 1;
          return;
        }
      }
      else
      {
        if(!is_valid_label(first_operand,ptr,num_line, am_filename,macro_table,symbol_table,0))
        {
          *error_found = 1;
          return;
        }
      }
    }
    /* All other J-instructions require a valid target label */
    else
    {
      if(!is_valid_label(first_operand,ptr,num_line, am_filename,macro_table,symbol_table,0))
      {
        *error_found = 1;
        return;
      }
    }
  }
  /*Validate trailing syntax (no remaining commas or extraneous characters) */
  expect_comma =0;
  skip_whitespaces(ptr);/* Skip whitespaces is handled automatically inside handle_comma_syntax */
  if (!handle_comma_syntax(ptr, &expect_comma, num_line, am_filename))
  {
    *error_found = 1;
    return;
  }
  if(!white_char(ptr))/*If after skipping spaces we are not at the end of a line, it means there are unnecessary characters and this is an error.*/
  {
    printf( "Error in file %s at line %d: Extraneous text after command operands.\n", am_filename, num_line);
    *error_found = 1;
    return;
  }
  /*Encode operands into a binary instruction word and emit to memory image */
  word = build_instruction_word(inst, first_operand, second_operand, third_operand);
  if(word.word==0)
  {
    printf( "Error in file %s at line %d: There is an invalid register operand.\n", am_filename, num_line);
    *error_found = 1;
    return;
  }
  /* Insert the validated binary instruction word into the code memory image with overflow check */
  if (!emit_code_word(word))
  {
    printf("Error in file %s at line %d: Instruction memory limit exceeded (Code Image Overflow).\n", am_filename, num_line);
    *error_found = 1;
    return;
  }
}


/*********************************************************************************
 * Function: find_instruction
 * Description: Looks up an instruction structure by opcode command name.
 * Parameters:
 *    - command_name: String name of the instruction (e.g., "add", "beq").
 * Returns:
 *    - Pointer to InstructionLookup struct if found, NULL otherwise.
 *********************************************************************************/
const InstructionLookup* find_instruction(const char *command_name)
{
  int i;/* Loop counter used to iterate through the instruction table entries */
  /* Validate input pointer to prevent dereferencing a NULL string */
  if (command_name == NULL)
  {
    return NULL;
  }
  
  for (i = 0; i < INSTRUCTION_COUNT; i++)/*As you go through the entire instruction table*/
  {
    /*Compare the target command name with the current table entry */
    if (strcmp(command_name, instruction_table[i].name) == 0)
    {
      return &instruction_table[i];/* Command data found */
    }
  }
  return NULL; /* The command does not exist */
}

/*********************************************************************************
 * Function: extract_operand
 * Description: Extracts a single operand token from the input line.
 * Parameters:
 *    - ptr: Double pointer to the current buffer position.
 *    - operand_out: Output array to store the extracted token.
 * Returns:
 *    - 1 if an operand was successfully extracted, 0 otherwise.
 * Notes:
 *    - Advances *ptr past the operand and trailing whitespace.
 *********************************************************************************/
int extract_operand(char **ptr, char *operand_out)
{
    int i = 0;/* Character index counter for the destination buffer */
    if(ptr==NULL||*ptr==NULL||operand_out==NULL)/*Validate input pointers to prevent null pointer dereferencing */
    {
      if(operand_out!=NULL)
        operand_out[0]='\0';/* Ensure empty string output on invalid input */
      return 0;
    }
    /*Skip leading whitespace and check if starting at a comma or end-of-line */
    if(white_char(ptr)|| **ptr == ',')
    {
       operand_out[0] = '\0';
      return 0; /*Operand not extracted*/
    }

    /* Copy the operand characters until a space, comma, end of line, or carriage return is encountered */
    while (**ptr != '\0' && **ptr != '\n'&& !isspace((unsigned char)**ptr)&& **ptr != ',') 
    {
      if(i<MAX_LINE_LEN-1)/* Prevent buffer overflow in destination array */
      {
        operand_out[i]=**ptr;
        i++;
      }
      (*ptr)++;/* Promote the main pointer */ 
    }
    operand_out[i] = '\0';/* Close the operand string with a terminator */
    skip_whitespaces(ptr);/* Skipping extra spaces after the end of the operand */
    return (i>0);/* Return success status based on whether characters were extracted */ 
}

/*********************************************************************************
 * Function: is_valid_number
 * Description: Validates whether a string is a valid integer within byte bounds.
 * Parameters:
 *    - operand: String representation of the number.
 *    - byte_size: Field allocation size in bytes (1, 2, or 4).
 * Returns:
 *    - 1 if valid and within range.
 *    - 0 if syntax is invalid or byte_size is unsupported.
 *    - 2 if the value exceeds allocated bit bounds.
 * Notes:
 *    - Handles negative overflow checks safely using standard 2's complement bounds.
 *********************************************************************************/
int is_valid_number(const char *operand, int byte_size)
{
  const char *ptr = operand;/* Pointer used to iterate through the characters of the input string */
  long neg_val =0;/* Aggregate negative values ​​only */
  int sign =1;/* Stores the sign of the number: +1 for positive/unspecified, -1 for negative */
  int digit;/* Stores the current extracted numeric digit */
  long min_val, max_val;/* Range boundary variables defined based on the specified byte_size */
  if (operand == NULL||*operand=='\0')/*Validate pointer integrity and check for an empty string*/
    return 0;
  if(*ptr=='+'||*ptr=='-')/*Parse potential leading sign character ('+' or '-')*/
  {
    if (*ptr == '-')
      sign = -1;
    ptr++;
  }
  if (!isdigit((unsigned char)*ptr))/* There must be at least one digit after the sign */
    return 0;
    
  /*Determine lower and upper numeric boundaries based on the specified byte size */
  if (byte_size == 1)
  {
    min_val = MIN_BYTE_VAL;
    max_val = MAX_BYTE_VAL;
  } 
  else if (byte_size == 2)
  {
    min_val = MIN_TWOBYTE_VAL;
    max_val = MAX_TWOBYTE_VAL;
  } 
  else if(byte_size ==4)
  { /* 32-bit word boundary */
    min_val = MIN_WORD_VAL;
    max_val = MAX_WORD_VAL;
  } 
  else
  {
    return 0;/* Unsupported byte size provided */
  }
  while(*ptr!='\0')/*Convert string characters to numeric value and check for arithmetic overflow */
  {
    if (!isdigit((unsigned char)*ptr))/*If the operand is not a number*/
      return 0;
    digit = *ptr - '0';
    
    if (neg_val < (MIN_WORD_VAL + digit) / 10L)/* Overflow check before applying multiplication and subtraction on the accumulated negative value */
      return 2;/* Value exceeds minimum representable limits during computation */
    neg_val = neg_val * 10L - digit;
    ptr++;
  }
  if(sign ==-1)/* Checking compliance with the requested range according to the original sign */
  {
    if (neg_val < min_val)/* The variable neg_val is already negative */
      return 2;
  }
  else
  {
    if (neg_val < -max_val)/* For a positive number, make sure it doesn't exceed the upper limit before becoming positive */
      return 2;
  }
  return 1;/* Number is syntactically valid and strictly within the expected limits */
}

/*********************************************************************************
 * Function: is_valid_label
 * Description: Full semantic validation of a label used as an operand.
 * Parameters:
 *    - operand: Label string to validate.
 *    - ptr: Double pointer to line position.
 *    - num_line: Current line number.
 *    - am_filename: Current file name.
 *    - macro_table: Macro table for keyword collision checks.
 *    - symbol_table: Symbol table for duplication checks.
 *    - check_symbol_table: Flag indicating whether to check existence in symbol table.
 * Returns:
 *    - 1 if valid, 0 otherwise (prints error messages for invalid conditions).
 *********************************************************************************/
int is_valid_label(const char *operand,char **ptr, int num_line, const char *am_filename,MacroNode *macro_table,const SymbolNode *symbol_table, int check_symbol_table)
{
  char label_name[MAX_LINE_LEN];/* Local buffer to store the cleaned label name after verification */
  switch(check_label_name((char*)operand, label_name))/*Checking the correctness of the label name itself*/
  {
    case LONGER_LABEL:
      /* Label exceeds the maximum allowed character limit */
      printf( "Error in file %s at line %d: The label name is longer than 31 characters.\n",am_filename,num_line);/*Print an error message*/
      return 0;
    case WRONG_FIRST_CHAR:
      /* Labels must start strictly with an alphabetic letter (A-Z, a-z) */
      printf( "Error in file %s at line %d: Invalid label name: first character is not an alphabetic letter\n",am_filename,num_line);/*Print an error message*/
      return 0; 
    case FOREIGN_CHAR:
      /* Labels can only contain alphanumeric characters */
      printf( "Error in file %s at line %d: The label name has foreign characters that are not numbers or letters.\n",am_filename,num_line);/*Print an error message*/    
      return 0;
    default:/* Syntax check passed successfully */
      break;
  }
  if(check_used_name(operand))/*Ensure label name is not a language-reserved keyword*/
  {
    printf( "Error in file %s at line %d: label name '%s' is a reserved keyword\n",am_filename,num_line,label_name);/*Print an error message*/
    return 0;
  }
  if(check_used_macro(operand,macro_table))/*Prevent label name collisions with previously defined macro names */
  {
    printf( "Error in file %s at line %d: Label name '%s' cannot be the same as a macro name\n", am_filename, num_line, label_name);
    return 0;
  }
  if(check_symbol_table)/*Optionally check for duplicates in the symbol table*/
  {
    if(is_symbol_exists(symbol_table, operand))
    {/* Symbol already exists in the symbol table */
      printf( "Error in file %s at line %d: Symbol '%s' is already defined.\n",am_filename, num_line, label_name);
      return 0;
    }
  }
  return 1;/* All validation checks passed successfully */
}
