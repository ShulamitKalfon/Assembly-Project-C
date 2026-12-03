/***********************************************************************************************
* Filename: preassemblerfunc.h
* Description: Header file that centralizes the interfaces, prototypes and error constants
* for the auxiliary parsing and storage functions of the pre-assembler (macro expansion) phase.
*
* The main function of the file is to define functions that enable syntactic verification 
* of macro definitions (mcro...mcroend), safe extraction of macro names, insertion and building 
* of the dynamic macro lookup table, and search functionality during macro deployment.
*
* Error constants for macro name validation (macro definitions):
* - LONGER_MACRO (1): Error code indicating that the macro name length exceeds 31 characters.
* - WRONG_FIRST_CHAR (2): Error code indicating that the macro name does not start with an alphabetic letter.
* - FOREIGN_CHAR (3): Error code indicating that the macro name contains forbidden non-alphanumeric characters.
* - MISSING_MACRO_NAME (4): Error code indicating that the macro name is missing from the declaration line.
*
* Dependencies and header files included:
* - "globals.h": The main configuration file containing basic data structures (such as MacroNode 
*   and MacroLine) and shared assembler constants.
* - "utils.h": Provides common utility routines (such as whitespace skipping and string token helpers).
***********************************************************************************************/

#ifndef PREASSEMBLERFUNC_H
#define PREASSEMBLERFUNC_H
#include "globals.h"
#include "utils.h"
#define LONGER_MACRO 1
#define WRONG_FIRST_CHAR 2
#define FOREIGN_CHAR 3
#define MISSING_MACRO_NAME 4

/**
 * @brief Checks if a given string starts with the macro declaration keyword ('mcro').
 * 
 * @param wordptr Pointer to the character array to check.
 * @return int 1 if 'mcro' is followed by whitespace or string end, 0 otherwise.
 */
int check_mcro(const char *wordptr); 

/**
 * @brief Checks if a given string starts with the macro end keyword ('mcroend').
 * 
 * @param ptr Pointer to the character array to check.
 * @return int 1 if 'mcroend' is followed by whitespace or string end, 0 otherwise.
 */
int check_mcroend(const char *ptr);

/**
 * @brief Extracts, measures, and validates a macro name from a given string.
 * 
 * Checks for missing names, invalid leading characters, non-alphanumeric characters,
 * or length exceeding the maximum allowed size.
 * 
 * @param ptr Pointer to the position where the macro name begins.
 * @param len Initial length counter (typically 0).
 * @param macro_name Buffer where the extracted macro name will be stored.
 * @return int 0 if valid, or an error status code (MISSING_MACRO_NAME, 
 *         WRONG_FIRST_CHAR, FOREIGN_CHAR, LONGER_MACRO).
 */
int keep_mcro_name(char *ptr,int len,char macro_name[]);

/**
 * @brief Allocates and prepends a new MacroNode to the macro lookup table.
 * 
 * @param table Address of the head pointer of the MacroNode linked list.
 * @param name The name of the new macro to register.
 * @return MacroNode* Pointer to the newly allocated MacroNode structure.
 */
MacroNode* add_macro_to_table(MacroNode **table, const char *name);

/**
 * @brief Appends a line of text to the dynamic linked list of lines inside a macro.
 * 
 * @param macro Pointer to the target MacroNode where the line will be appended.
 * @param line The string line of code to store in the macro body.
 */
void add_line_to_macro(MacroNode *macro, const char *line);

/**
 * @brief Searches the macro table for a macro matching the target name.
 * 
 * @param macro_table Pointer to the head of the MacroNode list.
 * @param first_word The identifier string to search for.
 * @return MacroNode* Pointer to the matching MacroNode if found, or NULL otherwise.
 */
MacroNode* find_macro(MacroNode *macro_table,char *first_word);

/**
 * @brief Checks if a macro name is already present in the existing macro table.
 * 
 * @param macro_name The string name to check.
 * @param macro_table Pointer to the head of the macro linked list.
 * @return int 1 if the name is already used, 0 otherwise.
 */
int check_used_macro(const char macro_name[],const MacroNode *macro_table);

/**
 * @brief Deallocates all memory associated with the entire macro table.
 * 
 * Iterates through each macro node, releasing both the line content linked list
 * and the nodes themselves.
 * 
 * @param macro_table Pointer to the head of the macro list to be freed.
 */
void free_macro_table(MacroNode *macro_table);

/**
 * @brief Frees a linked list of stored macro line structures.
 * 
 * @param head Pointer to the head of the MacroLine linked list.
 */
void free_macro_lines(MacroLine *head);
#endif
