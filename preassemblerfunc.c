/***********************************************************************************************
* Filename: preassemblerfunc.c
* Description: Implementation of the auxiliary parsing routines, syntactic validation checks,
* and lookup table operations for the pre-assembler phase of the assembler.
*
* This file implements the concrete logic required to parse and process macro declarations.
* It verifies the correctness of macro start/end boundaries, validates macro names against 
* syntax rules and reserved language keywords, manages memory allocation for the macro table 
* (implemented as dynamic linked lists), and maps macro names back to their expanded body lines.
*
* Key Functions Implemented:
* - check_mcro: Checks if a read word exactly matches the macro opening keyword ("mcro").
* - check_mcroend: Verifies if a line contains the macro termination keyword ("mcroend").
* - keep_mcro_name: Extracts a macro name from a line and performs rigorous length, alphabet, 
*   and character set validation checks.
* - add_macro_to_table: Dynamically allocates and initializes a new MacroNode and inserts 
*   it at the head of the macro lookup table.
* - add_line_to_macro: Allocates memory for a MacroLine structure and appends a line of code 
*   to the tail of the specified macro's statement list.
* - find_macro: Performs a linear lookup in the macro table by name to find matches for expansion.
*
* Dependencies and header files included:
* - <stdio.h>, <stdlib.h>, <string.h>, <ctype.h>: Standard C libraries for I/O and string operations.
* - "preassemblerfunc.h": Declarations and error macro constants for the functions in this file.
* - "globals.h": Core structures, system limits, and global constants.
* - "utils.h": General utilities for skipping whitespace and releasing dynamically allocated blocks.
***********************************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "preassemblerfunc.h"
#include "globals.h"
#include "utils.h"

/**
 * @brief Checks if a given string starts with the macro declaration keyword ('mcro').
 * 
 * Ensures 'mcro' is followed by a valid whitespace character or end-of-string
 * to avoid matching partial words.
 * 
 * @param ptr Pointer to the text line position to evaluate.
 * @return int 1 if 'mcro' declaration is detected, 0 otherwise.
 */
int check_mcro(const char *ptr)
{
  if (!ptr)/*If the pointer passed is NULL*/
    return 0;
  if ((strncmp(ptr, "mcro",4) == 0)&& (ptr[4] == ' ' || ptr[4] == '\t' || ptr[4] == '\n' || ptr[4] == '\0'))/*Checks that there are no unnecessary characters after the word mcro*/
    return 1;/* Valid macro declaration keyword identified */
  else
    return 0;/* Token is not a macro declaration keyword */
}

/**
 * @brief Extracts and validates a macro name from a string input.
 * 
 * Copies characters into the macro_name buffer while verifying that the first character
 * is alphabetical, subsequent characters are alphanumeric/underscores, and total length
 * stays within bounds.
 * 
 * @param ptr Pointer to the start of the macro name string.
 * @param len Initial offset length.
 * @param macro_name Target buffer to store the extracted name.
 * @return int Status code: 0 on success, or specific error code.
 */
int keep_mcro_name(char *ptr,int len,char macro_name[])
{
  if (*ptr == '\n' || *ptr == '\r' || *ptr == '\0')/*Check if the line ends prematurely before a macro name is declared */
  {
      return MISSING_MACRO_NAME;
  }
  if(*ptr<'A'||(*ptr>'Z'&&*ptr<'a')||*ptr>'z')/*If the first character is not an alphabetic letter*/
  {
    return WRONG_FIRST_CHAR;
  }
  else
  {
    macro_name[len] = *ptr;/*Insert characters into an array that stores the macro name*/
    len++;/*Update macro name length*/
    ptr++;
  }
  while (*ptr != ' ' && *ptr != '\t' && *ptr != '\n' && *ptr != '\0')/*As long as you don't vote for a white character*/
  {
    if(len >= MAX_MCRO_LEN-1)/*If the length of the macro name is greater than 31, the function returns 1.*/
      return LONGER_MACRO;
    if((*ptr<'0'||(*ptr>'9'&&*ptr<'A')||(*ptr>'Z'&&*ptr<'a')||*ptr>'z')&&*ptr!='_')/*The macro name has foreign characters that are not numbers or letters or an underscore.*/
    {
      return FOREIGN_CHAR;
    }
    macro_name[len] = *ptr;/*Insert characters into an array that stores the macro name*/
    len++;/*Update macro name length*/
    ptr++;
  }
  macro_name[len] = '\0';/*Update at the end of a string terminator*/
  return 0;/*If the name length is correct, the function returns 0.*/
}

/**
 * @brief Allocates dynamic memory for a new MacroNode and inserts it at the head of the table.
 * 
 * Terminates execution if dynamic allocation fails.
 * 
 * @param table Pointer to the head pointer of the macro list.
 * @param name Name of the macro to create.
 * @return MacroNode* Pointer to the newly created macro node.
 */
MacroNode* add_macro_to_table(MacroNode **table, const char *name)
{
  MacroNode *new_node = (MacroNode *)malloc(sizeof(MacroNode));/*Assigning a new location to a new node in the macro list*/
  if (!new_node)
  {
    printf("Memory allocation failed for macro node\n");/*Checking the success of memory allocation*/
    exit(1);
  }
  strcpy(new_node->name, name);/*Update the macro name*/
  new_node->lines_head = NULL;
  new_node->lines_tail = NULL;
  new_node->next = *table;/*Updates the next element of new_node to the element that was previously at the top of the table.*/
  *table = new_node;/*The new macro is updated to the top of the table.*/
  return new_node;/*Returns the node of the new macro*/
}

/**
 * @brief Appends a line of text to the specified macro's linked list of body lines.
 * 
 * Maintains both head and tail pointers on the macro structure to achieve O(1) insertion time.
 * 
 * @param macro Pointer to the target macro structure.
 * @param line String containing the code line to store.
 */
void add_line_to_macro(MacroNode *macro, const char *line)
{
  MacroLine *new_line;/* Pointer to hold dynamically allocated memory for the new macro line node */
  if (!macro || !line)/*Validate input pointers to prevent dereferencing NULL pointers */
    return;
  
  new_line= (MacroLine *)malloc(sizeof(MacroLine));/*Allocating a new memory location for a node in MacroLine*/
  if (!new_line)/*Checking the success of memory allocation*/
  {
    printf("Memory allocation failed for macro line\n");
    exit(1);
  }
  strcpy(new_line->line_content, line);/*Copy the received line of code value to the function new_line*/
  new_line->next = NULL;/*Updating the node coming to new_line to point to NULL*/
  if (macro->lines_head == NULL)/*If line is the first line of code of the macro*/
  {
    macro->lines_head = new_line;/*Update the first line of code of the macro*/
    macro->lines_tail = new_line;/*Updating the first row as the last row because there are no more updated rows in the macro*/
  }
  else/*In the case of the current line of code, the first line of code in the micro*/
  {
    macro->lines_tail->next = new_line;/*Add the following line of code after the last updated line.*/
    macro->lines_tail = new_line;/*And the last line is now the updated line.*/
  }  
}

/**
 * @brief Searches the linked list of macros for a macro with a specific name.
 * 
 * @param macro_table Head of the macro list to search.
 * @param first_word String identifier of the macro name to find.
 * @return MacroNode* Pointer to matching macro structure, or NULL if not found.
 */
MacroNode* find_macro(MacroNode *macro_table,char *first_word)
{
  /* Pointer cursor tracking current node during list traversal */
  MacroNode *current = macro_table;

  /*  Validate input parameters to prevent null pointer dereferencing */
  if (current == NULL || first_word == NULL)
  {
    return NULL;
  }
  while(current!=NULL)/*Skipping the macro table*/
  {
    if(strcmp(current->name,first_word)==0)/*Checking if the macro name is equal to the first word*/
  {
    return current;/*Returns the found macro*/
  }
  current=current->next;/*Find the next macro*/
  }
  return NULL;/* Target macro was not found in table */
}

/**
 * @brief Checks if a string starts with the macro end declaration keyword ('mcroend').
 * 
 * @param ptr Pointer to the string position to evaluate.
 * @return int 1 if 'mcroend' is present and bounded by whitespace, 0 otherwise.
 */
int check_mcroend(const char *ptr)/*The function accepts a pointer to a word and returns 1 if it is a macroend declaration word and 0 if not*/
{
  if (!ptr)/*If the pointer passed is NULL*/
    return 0;
  if (strncmp(ptr, "mcroend", 7) == 0 && (ptr[7] == ' ' || ptr[7] == '\t' || ptr[7] == '\n' || ptr[7] == '\0'))/*When we have definitely reached the end of the macro*/
    return 1;/* Valid macro end declaration keyword identified */
  else
    return 0;/* Token is not a macro end keyword */
}

/**
 * @brief Verifies whether a given macro name already exists in the macro list.
 * 
 * @param macro_name Name string to test.
 * @param macro_table Head of the current macro linked list.
 * @return int 1 if the macro name is already present, 0 if unique.
 */
int check_used_macro(const char macro_name[],const MacroNode *macro_table)
{
  const MacroNode *head_table_func = macro_table;/*A pointer of type MacroNode that receives the value of the table's head to work on in a function.*/
  /* Validate input arguments to avoid null pointer dereferencing */
  if (macro_name == NULL)
  {
    return 0;
  }
  while(head_table_func!=NULL)/*Skip the macro table as long as it is not empty.*/
  {
    if(strcmp(head_table_func->name,macro_name)==0)/*If the table has a macro name that is the same as the new macro name*/
      return 1;/* Name collision found: macro already exists */
    head_table_func=head_table_func->next;/*Advance the index to point to the next element in the list*/
  }
  return 0;/* Target macro name is unique and not in table */
}

/**
 * @brief Recursively frees all MacroLine elements in a dynamic linked list.
 * 
 * @param head Pointer to the first line node to free.
 */
void free_macro_lines(MacroLine *head)
{
  MacroLine *curr_line = head;/* Cursor tracking current macro line node being deallocated */
  MacroLine *next_line = NULL;/* Temporary pointer storing reference to the next macro line node */
  while (curr_line != NULL)/*A loop that goes through the list until it reaches the end.*/
  {
    next_line = curr_line->next;/*Saving the address of the next node in memory before performing the release*/
    free(curr_line);/*Freeing the node's memory*/
    curr_line = next_line;/*Advance the cursor to the next previously saved line.*/
  }
}

/**
 * @brief Traverses and deallocates the entire MacroNode table, including all contained lines.
 * 
 * @param macro_table Head pointer of the macro list to destroy.
 */
void free_macro_table(MacroNode *macro_table)/*The function receives a macro table and frees the memory, the function returns nothing.*/
{
  MacroNode *curr_macro = macro_table;/* Cursor tracking current macro node being deallocated */
  MacroNode *next_macro = NULL;/* Temporary pointer storing reference to the next macro node in table */
  while(curr_macro!=NULL)/*Go through the entire table until there are no macros.*/
  {
    next_macro=curr_macro->next;/*Save the pointer to the next macro in the list*/
    free_macro_lines(curr_macro->lines_head);/*Releasing the internal row list*/
    free(curr_macro);/*Releasing the macro node itself*/
    curr_macro = next_macro;/*Moving to the next member*/
  }
}
