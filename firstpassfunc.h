/***********************************************************************************************
* Filename: firstpassfunc.h
* Description: Header file that centralizes the interfaces, prototypes and error constants
* for the auxiliary functions of the first pass in assembler.
*
* The main function of the file is to define the functions that enable syntactic analysis and matching of code and data instructions, building the symbol table,
* and controlled management of the instruction counter (IC) and counter (DC).
*
* Error constants for label validation (macro definitions):
* - LONGER_LABEL (1): Error code indicating that the label length exceeds 31 characters.
* - WRONG_FIRST_CHAR (2): Error code indicating that the label does not start with an alphabetic character.
* - FOREIGN_CHAR (3): Error code indicating that the label contains forbidden characters instead of alphanumeric characters.
*
* Dependencies and header files included:
* - "utils.h": Provides general utility functions for working with strings, skipping whitespace, and memory management.
* - "data_image.h": Interface for managing a list (Data Image) for the .db, .dh, .dw, and .asciz directives.
* - "globals.h": the main configuration file containing basic data structures and system constants of the assembler.
***********************************************************************************************/

#ifndef FIRSTPASSFUNC_H
#define FIRSTPASSFUNC_H
#define LONGER_LABEL 1
#define WRONG_FIRST_CHAR 2
#define FOREIGN_CHAR 3
#include "utils.h"
#include "data_image.h"
#include "globals.h"

/**
 * @brief Checks if the given token represents a valid label definition ending with a colon.
 * @param first_word String token to inspect.
 * @return 1 if valid label declaration format, 0 otherwise.
 */
int check_colon(const char first_word[]);

/**
 * @brief Validates the syntax of a label candidate name.
 * @param ptr Pointer to the label string start.
 * @param label_name Buffer to store the extracted label name.
 * @return 0 on success, or an error code (LONGER_LABEL, WRONG_FIRST_CHAR, FOREIGN_CHAR).
 */
int check_label_name(char *ptr,char label_name[]);

/**
 * @brief Identifies the type of a data directive (.db, .dh, .dw, .asciz).
 * @param str Token string to check.
 * @return Directive type enum value.
 */
DataDirectiveType get_data_directive_type(const char *str);

/**
 * @brief Parses numeric data directives (.db, .dh, .dw) and adds values to the data image.
 * @param data_head Double pointer to the data image head node.
 * @param ptr Pointer to current parser location in line.
 * @param error_found Flag set to 1 on syntax or range error.
 * @param num_line Current line number in source.
 * @param am_filename Source file path.
 * @param byte_size Memory allocation size per value (1, 2, or 4).
 */
void process_data_directive(DataNode **data_head,char **ptr, int *error_found, int num_line,const char *am_filename, int byte_size);

/**
 * @brief Parses string directive (.asciz) and appends ASCII bytes to the data image.
 * @param data_head Double pointer to data image head node.
 * @param ptr Pointer to current parser position in line.
 * @param error_found Flag set to 1 on syntax error.
 * @param num_line Current line number.
 * @param am_file Source file path.
 * @param byte_size Storage size per character.
 */
void process_asciz_directive(DataNode **data_head, char **ptr, int *error_found, int num_line,const char *am_file, int byte_size);

/**
 * @brief Checks whether a line directive is .extern or .entry.
 * @param ptr Pointer to directive string.
 * @return 1 if .extern or .entry, 0 otherwise.
 */
int check_extern_or_entry(const char *ptr);

/**
 * @brief Checks if a line token matches a expected directive name exactly.
 * @param ptr Pointer to target token string.
 * @param directive Directive string to match against.
 * @return 1 on exact match followed by space/EOS, 0 otherwise.
 */
int is_directive(const char *ptr, const char *directive);

/**
 * @brief Processes an assembly instruction line, performing full validation and code generation.
 * @param ptr Double pointer to line position.
 * @param error_found Output error flag.
 * @param num_line Line number for errors.
 * @param am_filename File name for errors.
 * @param macro_table Macro lookup table pointer.
 * @param symbol_table Symbol table lookup pointer.
 */
void process_instruction(char **ptr, int *error_found, int num_line, const char *am_filename,MacroNode *macro_table,const SymbolNode *symbol_table);

/**
 * @brief Searches the instruction lookup table by command name.
 * @param command_name Instruction mnemonic string.
 * @return Pointer to instruction metadata struct, or NULL if non-existent.
 */
const InstructionLookup* find_instruction(const char *command_name);

/**
 * @brief Extracts a single operand string from a source line.
 * @param ptr Double pointer to current position in line.
 * @param operand_out Output buffer for extracted operand string.
 * @return 1 on success, 0 if operand missing or invalid.
 */
int extract_operand(char **ptr, char *operand_out);

/**
 * @brief Validates numeric operand syntax and range limits.
 * @param operand String representing the number.
 * @param byte_size Memory width (1, 2, or 4 bytes).
 * @return 1 if valid, 0 if syntax invalid, 2 if range exceeded.
 */
int is_valid_number(const char *operand, int byte_size);

/**
 * @brief Validates label syntax, keywords, macro names, and table existence.
 * @param operand Label string to test.
 * @param ptr Pointer to line context.
 * @param num_line Line number.
 * @param am_filename Source file name.
 * @param macro_table Macro table reference.
 * @param symbol_table Symbol table reference.
 * @param check_symbol_table 1 to enforce unique symbol check, 0 otherwise.
 * @return 1 if label is valid, 0 otherwise.
 */
int is_valid_label(const char *operand,char **ptr, int num_line, const char *am_filename,MacroNode *macro_table,const SymbolNode *symbol_table, int check_symbol_table);

#endif
