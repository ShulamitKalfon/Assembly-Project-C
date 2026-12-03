/***********************************************************************************************
* Filename: symbol.h
* Description: Header file that centralizes the interfaces and prototypes for managing 
* the symbol table within the assembler.
*
* The main function of the file is to define the operations on the symbol table, which is
* implemented as a dynamic linked list of labels. These operations include looking up symbols,
* relocating data label addresses after the first pass, and marking symbols as entry points (.entry).
*
* Dependencies and header files included:
* - "globals.h": The main configuration file containing basic data structures (including SymbolNode),
*   symbol type definitions (SymbolType), and system constants of the assembler.
***********************************************************************************************/
#ifndef SYMBOL_H
#define SYMBOL_H
#include "globals.h"

/**
 * @brief Updates data symbol addresses by adding ICF after the first pass.
 * @param head Pointer to the head of the symbol table.
 * @param ICF Final Instruction Counter value.
 */
void update_data_symbols_address(SymbolNode *head, int ICF);

/**
 * @brief Searches for a symbol in the table by its name.
 * @param head Pointer to the head of the symbol table.
 * @param name The name of the symbol to look for.
 * @return Pointer to the SymbolNode if found, or NULL otherwise.
 */
 
SymbolNode* find_symbol(SymbolNode *head, const char *name);

/**
 * @brief Inserts a new symbol to the end of the symbol table.
 * @param head Double pointer to the head of the symbol table.
 * @param name Name of the symbol to add.
 * @param address Address associated with the symbol.
 * @param type Symbol type (e.g., TYPE_DATA, TYPE_CODE).
 * @return 1 on success, 0 if symbol exists, or -1 on allocation failure.
 */
int add_symbol(SymbolNode **head, const char *name, int address, SymbolType type);

/**
 * @brief Checks if a symbol with a given name exists in the table.
 * @param head Read-only pointer to the head of the symbol table.
 * @param name The name of the symbol to check.
 * @return 1 if exists, 0 otherwise.
 */
int is_symbol_exists(const SymbolNode *head, const char *name);

/**
 * @brief Frees all dynamic memory allocated for the symbol table.
 * @param symbol_table Pointer to the head of the symbol table to free.
 */
void free_symbol_table(SymbolNode *symbol_table);
#endif
