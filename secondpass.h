/***********************************************************************************************
* Filename: secondpass.h
* Description: Header file that centralizes the public interface and function prototype 
* for the second pass of the assembler.
*
* The main function of this file is to expose the entry point of the second pass (run_second_pass),
* which handles the resolution of remaining local or external label addresses, completes the final
* binary machine word compilation, and orchestrates the writing of outputs.
*
* Dependencies and header files included:
* - <stdio.h>: Standard C I/O library utilized for handling file pointer parameters.
* - "globals.h": Main assembler configurations, structures (including SymbolNode, DataNode, 
*   and ExtNode), and constants.
***********************************************************************************************/

#ifndef SECONDPASS_H
#define SECONDPASS_H

#include <stdio.h>
#include "globals.h"

/**
 * @brief Executes the second pass of the assembler to complete binary translation.
 * 
 * Scans the pre-assembled source file (.am) a second time to resolve symbol 
 * addresses for branch and jump operands, validate and mark '.entry' symbols, 
 * and track external reference locations. If no assembly errors are encountered, 
 * it triggers the generation of the final output files (.ob, .ent, .ext).
 * 
 * @param am_file Pointer to the open pre-assembled source file (.am).
 * @param am_filename String containing the source file name.
 * @param macro_table Pointer to the head of the macro lookup table.
 * @param symbol_table Address of the pointer to the symbol table linked list.
 * @param data_head Address of the pointer to the data memory image linked list.
 * @param code_image Array holding the encoded machine words for instructions.
 * @param ext_list Address of the pointer to the external references tracking list.
 * @return int 1 on successful completion and file creation, 0 if errors were found.
 */

int run_second_pass(FILE *am_file, const char *am_filename, MacroNode *macro_table, SymbolNode **symbol_table, DataNode **data_head, MachineWord *code_image, ExtNode **ext_list);
#endif/* SECONDPASS_H */
