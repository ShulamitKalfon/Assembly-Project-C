/***********************************************************************************************
* Filename: symbol.c
* Description: Implementation file containing the core operations for managing and 
* manipulating the assembler's symbol table.
*
* The main function of this file is to implement the operations on the symbol table, which is
* structured as a dynamic linked list of SymbolNode structures. Specifically, it handles the 
* lookup of labels and the post-first-pass relocation of data symbols—adding the final 
* Instruction Counter (ICF) offset to all data label addresses to ensure correct positioning 
* after the code image segment in memory.
*
* Key Functions Implemented:
* - update_data_symbols_address: Relocates data symbols by adding the final ICF value to the 
*   addresses of all symbols marked as TYPE_DATA.
* - find_symbol: Performs a linear search in the symbol table using strcmp to find and return 
*   a symbol node by its label name.
*
* Dependencies and header files included:
* - <stdio.h>, <stdlib.h>, <string.h>: Standard C library headers for memory allocation and string operations.
* - "globals.h": The main configuration file containing the SymbolNode structure definition, 
*   SymbolType enum, and system limits.
* - "symbol.h": Interface file containing the function prototypes for the operations implemented here.
***********************************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "globals.h"
#include "symbol.h"

/*********************************************************************************
 * Function: update_data_symbols_address
 * Description: Relocates data symbols in the symbol table after the first pass.
 * Parameters:
 *    - head: Pointer to the head of the symbol table linked list.
 *    - ICF: Final Instruction Counter value from the first pass.
 * Notes:
 *    - Iterates through the symbol table and adds ICF to the address of every
 *      symbol marked as TYPE_DATA, effectively placing the data section directly
 *      after the instruction section in memory.
 *********************************************************************************/
void update_data_symbols_address(SymbolNode *head, int ICF)
{
    SymbolNode *curr = head;/* Pointer used to traverse through the symbol table linked list */  
    while (curr != NULL)/* Iterate through all symbol nodes until end of list */
    { 
        if (curr->type == TYPE_DATA) /* Update only labels that belong to the data section */
        {
            curr->address += ICF;/* Offset data address by the final instruction count */
        }
        curr = curr->next;/* Move to next symbol node in list */
    }
}

/*********************************************************************************
 * Function: find_symbol
 * Description: Searches for a symbol in the symbol table by name.
 * Parameters:
 *    - head: Pointer to the head of the symbol table linked list.
 *    - name: String containing the name (label) to search for.
 * Returns:
 *    - Pointer to the SymbolNode if found, or NULL if the symbol does not exist.
 * Notes:
 *    - Performs a linear search using strcmp.
 *********************************************************************************/
SymbolNode* find_symbol(SymbolNode *head, const char *name)
{
  SymbolNode *curr = head;/* Temporary cursor used to traverse the symbol table list */
  
  /*  Validate input parameters to avoid null pointer dereferencing */
  if (head == NULL || name == NULL)
  {
    return NULL;
  }
  /*Iterate through the linked list to find a symbol with matching name */
  while(curr!=NULL)
  {
    if(strcmp(curr->name, name)==0)/* Perform exact string comparison between stored symbol name and target name */
      return curr;/* Symbol match found, return node pointer */
    /* Advance cursor to the next symbol node in the list */
    curr = curr->next;
  }
  return NULL;/* Advance cursor to the next symbol node in the list */
}


/*********************************************************************************
 * Function: add_symbol
 * Description: Adds a new symbol node to the end of the symbol table list.
 * Parameters:
 *    - head: Double pointer to the head of the symbol table list (allows updating
 *            the head if the table is initially empty).
 *    - name: Name of the symbol/label to insert.
 *    - address: Memory address associated with the symbol.
 *    - type: Category of the symbol (e.g., TYPE_DATA, TYPE_CODE).
 * Returns:
 *    - 1 on success.
 *    - 0 if a symbol with the same name already exists.
 *    - -1 if memory allocation fails.
 * Notes:
 *    - Uses calloc to automatically zero-initialize fields.
 *    - Explicitly sets is_entry flag to 0 and safely truncates names exceeding
 *      MAX_LABEL_LEN - 1 characters.
 *********************************************************************************/
int add_symbol(SymbolNode **head, const char *name, int address, SymbolType type)
{
  SymbolNode *new_node;/* Pointer to hold memory allocated for the new symbol node */
  SymbolNode *current_node;/* Cursor pointer used to traverse through the linked list nodes */
  /*  Validate input parameters */
  if (head == NULL || name == NULL)
  {
    return -1;
  }
  current_node=*head;
  /* Check if the symbol already exists in the table */
  while (current_node != NULL)
  {
    if (strcmp(current_node->name, name) == 0)/* The symbol already exists in the table */
      return 0; /* Symbol already exists in table */
    current_node = current_node->next;
  } 
  new_node = (SymbolNode *)calloc(1, sizeof(SymbolNode));/* Allocating memory space and initializing all fields to zero using calloc */
  if (new_node == NULL)/*Checking the success of memory allocation*/
  {
    printf( "Error: Memory allocation failed for new symbol.\n");
    return -1;
  }
  /*Safely copy symbol name and ensure null termination */
  strncpy(new_node->name, name, MAX_LABEL_LEN-1);/*Copying the symbol name*/
  new_node->name[MAX_LABEL_LEN-1] = '\0'; 
  /*Assign address, type, and initial entry flag values */
  new_node->address = address;/*Updating the variables of symbol*/
  new_node->type = type;
  new_node->is_entry = 0;/* Explicitly initializing is_entry flag to 0 */
  new_node->next = NULL;
  if (*head == NULL)/*If the table is empty, add the first symbol.*/
  {
    *head = new_node;
    return 1;
  }
  /*Locate tail node and append new symbol at the end of list */
  current_node= *head;
  while (current_node->next != NULL)/*Find the last symbol in the table*/
  {
    current_node= current_node->next;
  }
  current_node->next = new_node;/*Update the new symbol as the next symbol after the last symbol in the table*/
  return 1;/*Locate tail node and append new symbol at the end of list */
}

/*********************************************************************************
 * Function: is_symbol_exists
 * Description: Checks whether a specific symbol exists in the table.
 * Parameters:
 *    - head: Pointer to the head of the symbol table (read-only access).
 *    - label_name: Name of the symbol/label to check.
 * Returns:
 *    - 1 if the symbol exists, or 0 if it does not.
 * Notes:
 *    - Light wrapper around linear search; useful for boolean presence checks.
 *********************************************************************************/
int is_symbol_exists(const SymbolNode *head, const char *label_name)/*A function that receives a pointer to a symbol table and the name of a label. The function checks if the label is already equal. If so, it returns 1. If not, it returns 0.*/ 
{
  const SymbolNode *current_symbol = head;/* Pointer cursor used to traverse through the symbol table list */
  /*Validate input parameters to prevent dereferencing NULL pointers */
  if (head == NULL || label_name == NULL)
  {
    return 0;
  }
  while (current_symbol != NULL)/*As long as we haven't reached the end of the symbol table*/
  {
  if (strcmp(current_symbol->name, label_name) == 0)/*If a symbol with the same name is found in the table*/
  {
    return 1;/* Match found: label already exists in table */
  }
  current_symbol = current_symbol->next;/*Promote the pointer to the next symbol in the table*/
  }
  return 0;/* No symbol with the given name was found */
}

/*********************************************************************************
 * Function: free_symbol_table
 * Description: Frees all memory allocated for the symbol table linked list.
 * Parameters:
 *    - symbol_table: Pointer to the head node of the symbol table to free.
 * Notes:
 *    - Safely stores a reference to the next node before freeing the current node.
 *********************************************************************************/
void free_symbol_table(SymbolNode *symbol_table)
{
  SymbolNode *curr_symbol = symbol_table;/* Pointer tracking the current symbol node being deallocated */
  SymbolNode *next_symbol = NULL;/* Temporary pointer holding reference to the next symbol node in the list */
  while(curr_symbol!=NULL)/*Go through the entire table until there are no symbols.*/
  {
    next_symbol=curr_symbol->next;/*Save the pointer to the next symbol in the list*/
    free(curr_symbol);/*Releasing the symbol node itself*/
    curr_symbol = next_symbol;/*Moving to the next member*/
  }
}
