/***********************************************************************************************
* Filename: preassembler.h
* Description: Header file that centralizes the interface and function prototype for the 
* pre-assembler (macro expansion) phase of the translation pipeline.
*
* The main function of the file is to define the entry point of the pre-assembler stage. 
* It processes the raw input assembly source file (.as), parses macro definitions, 
* stores them in a dynamic lookup table, and outputs an expanded assembly file (.am) 
* with all macro calls substituted by their stored body statements.
*
* Dependencies and header files included:
* - <stdio.h>: Standard I/O library utilized for handling the input and output file streams.
* - "globals.h": The main configuration file containing system limits, core data structures 
*   (including MacroNode), and shared type definitions.
***********************************************************************************************/

#ifndef PREASSEMBLER_H
#define PREASSEMBLER_H

#include <stdio.h>
#include "globals.h"

/**
 * @brief Implements the pre-assembler stage algorithm.
 * It reads the source file line-by-line. If a macro declaration ('mcro') 
 * is found, it registers the macro name in a dynamic linked list
 * and stores the subsequent lines until 'mcroend' is encountered.
 * Otherwise, it checks for macro calls and expands them in-place.
 *
 * @param input_file Pointer to the open source file (.as)
 * @param am_filename Path/name for the output file after macro expansion (.am)
 * @param file_name Name of the source file (for error reporting)
 * @param macro_table_out Pointer to store the output macro table head
 * @return int 1 on success, 0 if errors were found
 */
int preassembler(FILE *input_file, const char *am_filename, const char *file_name, MacroNode **macro_table_out);

#endif/* PREASSEMBLER_H */
