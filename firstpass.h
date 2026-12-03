/***********************************************************************************************
* Filename: firstpass.h
* Description: Header file that centralizes the public interface and function prototype 
* for the first pass of the assembler.
*
* The main function of this file is to expose the entry point of the first pass (run_first_pass),
* which coordinates the initial parsing of source statements, symbol collection, instruction counter
* management, and preliminary machine-word structuring.
*
* Dependencies and header files included:
* - <stdio.h>: Standard C I/O library.
* - "globals.h": Core assembler configuration, limits, and shared structures (such as SymbolNode, 
*   MacroNode, and DataNode).
***********************************************************************************************/

#ifndef FIRSTPASS_H
#define FIRSTPASS_H

#include <stdio.h>
#include "globals.h"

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
int run_first_pass(FILE *am_file, const char *am_filename, MacroNode *macro_table, SymbolNode **symbol_table, DataNode **data_head);
#endif
