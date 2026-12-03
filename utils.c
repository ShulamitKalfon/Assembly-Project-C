/***********************************************************************************************
* Filename: utils.c
* Description: Implementation of general-purpose utility functions, parsing helpers, 
* syntactic verification routines, and centralized memory management/cleanup operations.
*
* The main purpose of this file is to provide shared, modular helper functions used across 
* all stages of the translation pipeline (pre-assembler, first pass, second pass). These 
* helpers handle whitespace skipping, token extraction, numerical syntax checking, comma 
* verification, and robust recursive memory deallocation of dynamic linked lists to prevent 
* memory leaks.
*
* Key Functions Implemented:
* - white_char: Skips whitespaces/tabs in a line pointer and detects if the end of a code line 
*   or comment is reached.
* - get_first_word: Safely extracts the first non-whitespace token (word) from a given line.
* - skip_whitespaces: Advances a pointer past contiguous spaces and tabs.
* - get_number: Extracts a numeric operand string (including sign) from a line pointer.
* - check_extra_char: Verifies if any extraneous non-whitespace characters remain at the end of a line.
* - handle_comma_syntax: Enforces strict comma syntax rules between operand parameters and reports errors.
* - check_used_name: Checks if a string matches reserved processor assembly keywords or registers.
* - check_used_macro: Verifies if a macro name has already been defined in the macro table.
* - free_macro_lines & free_macro_table: Recursively deallocate heap memory of macro linked lists.
* - free_symbol_table: Recursively deallocates heap memory of the symbol table list.
* - free_ext_list: Deallocates heap memory of the external references list.
* - cleanup: Centralized destructor function that safely closes open file descriptors and frees all 
*   dynamically allocated structures at program termination or when errors occur.
*
* Dependencies and header files included:
* - <stdio.h>, <stdlib.h>, <string.h>, <ctype.h>: Standard C libraries.
* - "globals.h": Core assembler limits, dynamic structure definitions, and system tables.
* - "utils.h": Declares the public prototypes of the functions implemented in this file.
* - "data_image.h": Provides interfaces for managing and freeing the compiled data image segment.
* - "symbol.h": Contains the SymbolNode definitions and symbol management prototypes.
* - "preassemblerfunc.h": Provides interfaces for macro validation and properties.
***********************************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "globals.h"
#include "utils.h"
#include "data_image.h"
#include "symbol.h"
#include "preassemblerfunc.h"

/**
 * @brief Advances a string pointer past leading whitespace characters and checks for blank/comment lines.
 * 
 * Traverses non-newline whitespace characters (' ' and '\t') using the provided pointer reference. 
 * Determines whether the remainder of the line consists purely of whitespace, a line terminator 
 * ('\n', '\r', '\0'), or starts with an assembly comment character (';').
 * 
 * @param ptr Double pointer to the scanning position within the current line buffer.
 * @return int Returns 1 if the line is effectively empty, whitespace-only, or a comment; 0 if non-whitespace content remains.
 */
int white_char(char **ptr)
{
  if (ptr == NULL || *ptr == NULL)
  {
    return 1; 
  }
  while (**ptr != '\0' && isspace((unsigned char)**ptr) && **ptr != '\n')/*As long as there are white characters*/
  {
    (*ptr)++;/*Line pointer advancement - skipping whitespace characters*/
  }
  if (**ptr == '\n' || **ptr == '\r' || **ptr == '\0' || **ptr == ';')/*If we have reached the end of a line or a comment*/
  {
    return 1;/* Line contains no further processable assembly code */
  }
  return 0;/* Valid non-whitespace code token encountered */
}

/**
 * @brief Extracts the first non-whitespace word from an assembly line.
 * 
 * Advances past leading whitespaces using a temporary line pointer and copies characters 
 * into the target buffer until encountering a whitespace character, end-of-line delimiter, 
 * or reaching the maximum allowable buffer length (`MAX_LINE_LEN - 1`). Ensures proper 
 * null-termination of the output buffer.
 * 
 * @param copy_line Pointer to the input source line buffer.
 * @param first_word Pointer to the output buffer where the extracted word will be stored.
 */
void get_first_word(char *copy_line,char * first_word)
{
  int i=0;/* Character count index for tracking length and position in output buffer */
  char *p=copy_line;/* Working pointer scanning through the input line buffer */
  if (copy_line == NULL || first_word == NULL)
  {
    if (first_word != NULL) first_word[0] = '\0';
    return;
  }
  /* Copy consecutive non-whitespace characters into the output buffer */
  white_char(&p);
  while (*p != '\0' && !isspace((unsigned char)*p) && i < MAX_LINE_LEN - 1)/*As long as we haven't reached a space or the end of the line*/
  {
    first_word[i]= *p;
    i++;
    p++;
  }
  /* Append null terminator to form a valid C string */
  first_word[i]='\0';
}

/**
 * @brief Checks if there are trailing extraneous characters at the end of a line.
 * 
 * Advances past leading whitespaces from the current scanning position and checks 
 * whether any non-whitespace characters remain before reaching a line terminator 
 * ('\n', '\r', '\0'). Used to validate that no extra invalid text exists after 
 * complete operands or directives.
 * 
 * @param ptr Pointer to the scanning position within the line buffer.
 * @return int Returns 0 if no extra characters exist (clean line end); 1 if extraneous characters are detected.
 */
int check_extra_char(const char *ptr)
{
  /*  Validate input pointer to prevent null-pointer dereferencing */
  if (ptr == NULL)
    {
        return 0;
    }
  while (*ptr != '\0' && isspace((unsigned char)*ptr))/*Skipping spaces and tabs*/
  {
    ptr++;
  }
  /* Check if the end of line or string was reached cleanly */
  if (*ptr == '\0' || *ptr == '\n' || *ptr == '\r') 
  {
    return 0; /*there is no extra char*/
  }
  return 1;/* If there are other characters - this is an error*/
}

/**
 * @brief Advances a string pointer past inline whitespace characters (spaces and tabs).
 * 
 * Modifies the target string pointer directly by advancing it through consecutive space 
 * (' ') and horizontal tab ('\t') characters. Halts upon encountering any non-whitespace 
 * character, newline, or null-terminator.
 * 
 * @param ptr Double pointer to the scanning position within the current line buffer.
 */
void skip_whitespaces(char **ptr) 
{
  /* Validate input pointers to prevent null-pointer dereferencing */
  if (ptr == NULL || *ptr == NULL) 
    return;
  /* Advance pointer past inline whitespaces (spaces and horizontal tabs) */
  while (**ptr != '\0' &&(**ptr == ' ' || **ptr == '\t'))
  {
    (*ptr)++;/* Advance line pointer to next character */
  }
}

/**
 * @brief Validates whether a proposed identifier matches a reserved system keyword.
 * 
 * Compares the provided string against arrays of reserved system keywords, including 
 * instruction mnemonics (`INSTRUCTIONS`), CPU register identifiers (`REGISTERS`), 
 * and assembly directives/macro keywords (`RESERVE_WORDS`). Used to prevent illegal 
 * redefinitions of system terms when declaring macro or symbol names.
 * 
 * @param name The candidate string/identifier to validate.
 * @return int Returns 1 if the name matches a reserved keyword; 0 if the name is available.
 */
int check_used_name(const char name[])
{
  int saved=0;/*Inex passing through the array*/
  
  /* Check if candidate name collides with instruction mnemonics */
  while(INSTRUCTIONS[saved]!=NULL)
  {
    if(strcmp(INSTRUCTIONS[saved],name)==0)/*Check if the macro name is not the name of an instruction or directive*/
      return 1;
    saved++;
  }
  saved=0;
  while(REGISTERS[saved]!=NULL)/*Checking the macro name is not a register name*/
  {
    if(strcmp(REGISTERS[saved],name)==0)
      return 1;/* Match found: name is a reserved instruction mnemonic */
    saved++;
  }
  /* Check if candidate name collides with register identifiers ($0-$31) */
  saved=0;
  while(RESERVE_WORDS[saved]!=NULL)/*Checking the macro name is not a reserved name*/
  {
    if(strcmp(RESERVE_WORDS[saved],name)==0)
      return 1;/* Match found: name is a reserved assembly directive keyword */
    saved++;
  }
  /* No collision found - candidate name is valid for custom usage */
  return 0;
}


/**
 * @brief Deallocates all dynamic memory assigned to the external references linked list.
 * 
 * Safely traverses the ExtNode linked list (which records references to external 
 * symbols for `.ext` file generation), preserving the pointer to the next node 
 * prior to releasing the current node's memory.
 * 
 * @param ext_list Pointer to the head node of the ExtNode linked list to be freed.
 */
void free_ext_list(ExtNode *ext_list)
{
  ExtNode *curr_ext = ext_list;/* Cursor pointer tracking current external reference node being deallocated */
  ExtNode *next_ext = NULL;/* Temporary pointer storing reference to the next node in the list */
  /* Traverse the linked list until all external reference nodes are freed */
  while(curr_ext!=NULL)
  {
    next_ext=curr_ext->next;/* Preserve pointer reference to the next node in the list */
    free(curr_ext);/* Deallocate dynamic memory occupied by the current external reference node */
    curr_ext=next_ext;/* Advance traversal cursor to the saved next node */
  }
}

/**
 * @brief Performs a comprehensive resource cleanup for a single source file processing lifecycle.
 * 
 * Closes open file handlers (`.as` source and `.am` pre-assembled files), releases dynamically 
 * allocated string memory for filenames, and invokes the respective cleanup functions for all 
 * dynamic data structures: the macro table, symbol table, data image list, and external references list.
 * 
 * @param as_file Pointer to the input source file (`.as`).
 * @param am_file Pointer to the pre-assembled file (`.am`).
 * @param am_filename Dynamically allocated string containing the `.am` file path.
 * @param macro_table Pointer to the head node of the macro lookup table.
 * @param symbol_table Pointer to the head node of the symbol table.
 * @param data_head Pointer to the head node of the data image linked list.
 * @param ext_list Pointer to the head node of the external references linked list.
 */
void cleanup(FILE *as_file, FILE *am_file, char *am_filename, MacroNode *macro_table, SymbolNode *symbol_table, DataNode *data_head, ExtNode *ext_list)
{
  /* Safely close open assembly source file (.as) */
  if (as_file!=NULL)
  {
    fclose(as_file);/*Closing the input file*/
  }
  /* Safely close open pre-assembled source file (.am) */
  if (am_file!=NULL)
  {
    fclose(am_file);/*Closing the input file*/
  }
  /*  Deallocate dynamic string memory reserved for the pre-assembled filename */
  if (am_filename!=NULL)
  {
    free(am_filename);/*Freeing a filename string allocated in malloc*/ 
  }
  /*Deallocate the macro lookup table linked list */
  if(macro_table!=NULL)
  {
    free_macro_table(macro_table);/*Calling the macro table release function*/
  }
  /* Deallocate the symbol table linked list */
  if(symbol_table!=NULL)
  {
    free_symbol_table(symbol_table);/*Chiamata di una funzione che rilascerà la tabella*/
  }
  /* Deallocate the data image linked list */
  if (data_head!=NULL)
  {
    free_data_image(data_head);
  }
  /*  Deallocate the external references list populated during the second pass */
  if (ext_list != NULL)/* Release the External list collected in the second pass */
  {
    free_ext_list(ext_list);
  }
}

/**
 * @brief Extracts a numerical token (with an optional leading sign) from a string pointer.
 * 
 * Advances past leading whitespace, checks for an optional unary sign operator ('+' or '-'), 
 * and copies subsequent consecutive digits into the target destination buffer until a 
 * non-digit character or end-of-string is reached.
 * 
 * @param ptr Source string pointer containing the numerical token.
 * @param number Output buffer where the extracted numerical string will be stored.
 */
void get_number(char *ptr, char *number)
{
  int i=0;/* Character count index tracking the position in the destination output buffer */
  /* Validate input buffers to prevent null-pointer dereferencing */
  if(ptr==NULL||number==NULL)
  {
    if(number!=NULL)
      number[0]='\0';
    return;
  }
  /* Skip leading inline whitespace characters */
  skip_whitespaces(&ptr);/*Skipping spaces*/
  if (*ptr == '+' || *ptr == '-')/*Handling a plus or minus sign at the beginning of a number*/
  {
    number[i] = *ptr;
    i++;
    ptr++;
  }
  while (*ptr != '\0' && isdigit((unsigned char)*ptr))/*Copy only digits until meeting a space or non-digit character*/
  {
    number[i] = *ptr;
    i++;
    ptr++;
  }
  number[i] = '\0';/*Closing the number string*/
}

/**
 * @brief Validates comma syntax rules between assembly directive or instruction parameters.
 * 
 * Verifies that commas appear strictly between parameters, flagging errors for unexpected 
 * commas (e.g., multiple consecutive commas or leading commas), trailing commas at the end 
 * of a line, or missing commas when a new parameter is encountered without proper separation.
 * 
 * @param ptr Double pointer to the current position within the line buffer.
 * @param expect_comma Pointer to an integer flag indicating if a comma is expected next (1) or not (0).
 * @param num_line Current line number in the source file for error reporting.
 * @param am_filename Name of the pre-assembled source file being parsed.
 * @return int Returns 1 if comma syntax is valid; 0 if a syntax error is detected.
 */
int handle_comma_syntax(char **ptr, int *expect_comma, int num_line,const char *am_filename)
{
  skip_whitespaces(ptr);/* Skip only spaces and tabs before the next character */
  if (**ptr == ',')/*If you point to a comma*/
  {
    if (!(*expect_comma))/*If a comma is not expected, print an error message.*/
    {
      printf( "Error in file %s at line %d: Unexpected comma\n",am_filename,num_line);
      return 0;
    }
    (*ptr)++;/* Advance the pointer beyond the comma */
    *expect_comma = 0;/*Reset comma existence flag*/
    skip_whitespaces(ptr);/* Skip spaces following the comma to inspect the next token */
    if(**ptr == '\0' || **ptr == '\n' || **ptr == '\r')/*If we are at the end of a line and there is a comma at the end, prints an error*/
    {
      printf( "Error in file %s at line %d: After the last parameter\n",am_filename,num_line);
      return 0;
    }
    return 1;
  }
  /*Handle case where a comma was expected but not found */
  if (*expect_comma)
  {
    /* Flag error if extra parameters exist without required comma separation */
    if (**ptr != '\0' && **ptr != '\n' && **ptr != '\r')/*If there should be a comma and we are not at the end of a line, prints an error message.*/
    {
      printf( "Error in file %s at line %d: Missing comma between parameters\n",am_filename,num_line);
      return 0;
    }
  }
  return 1;/* There was no comma, but everything is syntactically correct */
}


