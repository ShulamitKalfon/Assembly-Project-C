/***********************************************************************************************
* Filename: utils.h
* Description: Header file that centralizes the public interface and function prototypes 
* for general utility routines, string parsing helpers, and memory cleanup operations.
*
* The main function of the file is to define common parsing operations (such as whitespace skipping, 
* first word extraction, and syntax comma validation) and safe heap memory deallocation 
* routines for dynamic metadata structures (symbol table, macro table, data image, and external reference list).
*
* Dependencies and header files included:
* - "globals.h": Core assembler configuration, dynamic list structs (SymbolNode, MacroNode, ExtNode), and limits.
* - "data_image.h": Structures and types representing the compiled data image segment (DataNode).
***********************************************************************************************/

#ifndef UTILS_H
#define UTILS_H
#include "globals.h"
#include "data_image.h"

/**
 * @brief Advances a string pointer past spaces and tabs, checking for line endings.
 * 
 * Skips whitespace characters and determines whether the pointer has reached 
 * an end-of-line marker (newline, null terminator) or a comment character (';').
 * 
 * @param ptr Address of the character pointer to advance.
 * @return int 1 if the line has ended or contains only trailing comments/spaces, 0 otherwise.
 */
int white_char(char **ptr);

/**
 * @brief Extracts the first non-whitespace word from a given line of text.
 * 
 * @param copy_line Source string line.
 * @param first_word Output buffer to store the extracted word.
 */
void get_first_word(char *copy_line,char * first_word);

/**
 * @brief Checks if extraneous non-whitespace characters remain at the end of a line.
 * 
 * @param ptr Pointer to the string position to evaluate.
 * @return int 1 if extra characters exist, 0 if only whitespaces/line endings remain.
 */
int check_extra_char(const char *ptr);

/**
 * @brief Advances a pointer past leading space and tab characters.
 * 
 * @param ptr Address of the character pointer to advance.
 */
void skip_whitespaces(char **ptr);

/**
 * @brief Checks if a given identifier is a reserved word (assembly instruction, register, or directive).
 * 
 * @param name String identifier to validate.
 * @return int 1 if the name is reserved (invalid for custom labels/macros), 0 if allowed.
 */
int check_used_name(const char name[]);

/**
 * @brief Deallocates all memory associated with the external references linked list.
 * 
 * @param ext_list Pointer to the head of the ExtNode list.
 */
void free_ext_list(ExtNode *ext_list);

/**
 * @brief Frees all dynamically allocated memory structures and closes open file handles.
 * 
 * Serves as a central cleanup utility called at the end of assembly processing 
 * or upon encountering critical errors.
 * 
 * @param as_file Handle to the open .as input file (can be NULL).
 * @param am_file Handle to the open .am input file (can be NULL).
 * @param am_filename Dynamically allocated string containing the .am filename (can be NULL).
 * @param macro_table Pointer to the head of the macro linked list (can be NULL).
 * @param symbol_table Pointer to the head of the symbol linked list (can be NULL).
 * @param data_head Pointer to the head of the data image linked list (can be NULL).
 * @param ext_list Pointer to the head of the external references list (can be NULL).
 */
void cleanup(FILE *as_file, FILE *am_file, char *am_filename, MacroNode *macro_table, SymbolNode *symbol_table, DataNode *data_head, ExtNode *ext_list);

/**
 * @brief Parses and extracts an integer number string (including optional sign).
 * 
 * @param ptr Pointer to the start of the numeric text segment.
 * @param number Output buffer to store the extracted number characters.
 */
void get_number(char *ptr, char *number);

/**
 * @brief Validates and updates comma syntax between command parameters.
 * 
 * Ensures commas correctly separate arguments, detects unexpected leading commas, 
 * missing commas between items, or dangling commas at line endings.
 * 
 * @param ptr Address of the character pointer inspecting the parameter line.
 * @param expect_comma Pointer to a boolean flag tracking whether a comma is currently expected.
 * @param num_line Current line number being parsed (for error reporting).
 * @param am_filename Source file name being parsed (for error reporting).
 * @return int 1 if syntax is valid, 0 if a syntax error was detected and printed.
 */
int handle_comma_syntax(char **ptr, int *expect_comma, int num_line,const char *am_filename);

#endif
