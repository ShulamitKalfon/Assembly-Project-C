/***********************************************************************************************
* Filename: secondpassfunc.h
* Description: Header file that centralizes the interfaces and prototypes for the auxiliary
* functions, formatting routines, and file output operations of the second pass in the assembler.
*
* The main function of the file is to define the interfaces that enable final instruction decoding,
* resolving of label operand references, completing binary machine code encoding, and orchestrating
* the generation of the final output files (.ob, .ext, .ent).
*
* Dependencies and header files included:
* - <stdio.h>: Standard I/O library utilized for writing output file streams.
* - "globals.h": The main configuration file containing basic structures, limits, and system constants.
* - "symbol.h": Interface for looking up and managing labels within the completed symbol table.
* - "data_image.h": Interface representing the accumulated data image segment to be written.
* - "code_image.h": Interface for retrieving and updating machine words within the code image.
***********************************************************************************************/

#ifndef SECONDPASSFUNC_H
#define SECONDPASSFUNC_H
#include <stdio.h>
#include "globals.h"
#include "symbol.h"
#include "data_image.h"
#include "code_image.h"

/**
 * @brief Analyzes instructions in the second pass to identify labels needing encoding.
 * @param ptr Pointer to line buffer.
 * @param inst_name Extracted instruction opcode name.
 * @param label_to_encode Buffer to store extracted label string.
 * @param is_branch Output flag set to 1 if instruction is branch-relative.
 * @return 1 if a target label operand was extracted, 0 otherwise.
 */
int parse_instruction_for_second_pass(char *ptr,char *inst_name, char *label_to_encode,int *is_branch);

/**
 * @brief Extracts the label name operand from an instruction string.
 * @param ptr Pointer to operand scanning position.
 * @param label_to_encode Output buffer for the label string.
 * @return 1 if label name extracted successfully, 0 otherwise.
 */
int get_label_name(char *ptr, char *label_to_encode);

/**
 * @brief Allocates and creates a full file path string with an extension.
 * @param base_filename Base file name without extension.
 * @param extension File extension string to append (e.g., ".ob").
 * @return Allocated filename string, or NULL on failure.
 */
char *create_filename(const char *base_filename, const char *extension);

/**
 * @brief Outputs the final binary memory image to the object (.ob) file.
 * @param base_filename Target base filename.
 * @param code_image Array of instruction words.
 * @param ic_size Total size of instruction image in bytes.
 * @param data_head Head of data image linked list.
 * @param dc_size Total size of data image in bytes.
 * @return 1 on success, 0 on failure.
 */
int write_object_file(const char *base_filename, MachineWord *code_image, int ic_size, DataNode *data_head, int dc_size);

/**
 * @brief Writes symbol entries to the entry (.ent) file if entry symbols exist.
 * @param base_filename Target base filename.
 * @param symbol_table Symbol table linked list.
 * @return 1 on success, 0 on file failure.
 */
int write_entry_file(const char *base_filename, SymbolNode *symbol_table);

/**
 * @brief Writes external label references to the external (.ext) file if any were used.
 * @param base_filename Target base filename.
 * @param ext_list Head of external references list.
 * @return 1 on success, 0 on file failure.
 */
int write_extern_file(const char *base_filename, ExtNode *ext_list);

/**
 * @brief Coordinates writing of all target output files (.ob, .ent, .ext).
 * @param base_filename Target base filename.
 * @param code_image Array of instruction words.
 * @param ic_size Total instruction count in bytes.
 * @param data_head Head of data image linked list.
 * @param dc_size Total data count in bytes.
 * @param symbol_table Symbol table linked list.
 * @param ext_list External references list.
 * @return 1 if all operations succeed, 0 on any error.
 */
int build_output_files(const char *base_filename, MachineWord *code_image, int ic_size, DataNode *data_head, int dc_size, SymbolNode *symbol_table, ExtNode *ext_list);
#endif
