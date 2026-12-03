/*********************************************************************************
 * Function: preassembler
 * Description: Orchestrates the macro expansion pre-process. Reads a raw '.as' 
 *              source file, expands macro definitions into their constituent 
 *              statements, and outputs the macro-free expanded '.am' file.
 * Parameters:
 *    - input_file: Open file descriptor pointing to the raw '.as' input source file.
 *    - am_filename: Dynamically allocated string representing the destination '.am' file.
 *    - file_name: Original file name string utilized for contextual syntax error reports.
 *    - macro_table_out: Address of a pointer to return the populated MacroNode table.
 * Returns:
 *    - 1 on absolute success (macro expansion complete and output file successfully written).
 *    - 0 on any parsing, syntactic, or system-related error.
 *********************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "globals.h"
#include "utils.h"
#include "preassemblerfunc.h"

/**
 * @brief Implements the pre-assembler stage algorithm.
 * It reads the source file line-by-line. If a macro declaration ('mcro') 
 * is found, it registers the macro name in a dynamic linked list
 * and stores the subsequent lines until 'mcroend' is encountered.
 * Otherwise, it checks for macro calls and expands them in-place.
 */
int preassembler(FILE *input_file, const char *am_filename, const char *file_name, MacroNode **macro_table_out)
{
  char *check_line_ptr;/* Pointer used to check line end position and trailing characters */
  int ch;/* Character container for clearing long lines from buffer */
  int error_found=0;/* Error flag indicating whether syntax or parsing errors occurred */
  int num_line=0;/*line counter*/
  int len;/* Temporary length counter */
  int text_len;/* Calculate the length of the text up to the new line*/
  int is_too_long;/* Flag that checks if the line length exceeds the 80 character limit */
  int next_char;
  char macro_name[MAX_MCRO_LEN];/* Buffer for storing extracted macro name */
  char line[MAX_LINE_LEN];/* Primary line buffer reading input text */
  char *ptr;/* Scanning pointer traversing the current line buffer */
  char *after_macro_ptr;/* Auxiliary pointer tracking text position past macro call */
  int is_mcro=0;/* Flag indicating whether currently parsing inside a macro body */
  MacroNode *macro_table = NULL;/* Pointer to the head of the dynamic macro lookup table */
  MacroNode *current_macro = NULL;/* Pointer to the currently active macro node being populated */
  MacroNode *found=NULL;/* Pointer to a macro node retrieved during macro invocation search */
  MacroLine *curr_line;/* Pointer cursor for traversing macro line content linked list */
  char first_word[MAX_LINE_LEN];/* Buffer storing the first word extracted from a line */
  FILE *output_file = NULL;/* Output file handle for writing the pre-assembled .am file */
  /*Validate input function arguments */
  if (!input_file || !am_filename || !file_name || !macro_table_out)
  {
    printf("Error: Invalid null pointer arguments passed to preassembler.\n");
    return 0;
  }
  /*Open output file for writing expanded assembly code */
  output_file = fopen(am_filename, "w");/*Writing the output after its preassembler*/
  if (!output_file)
  {
    printf("Error: The output file could not be created: %s\n", am_filename);
    return 0;
  }
  
  *macro_table_out = NULL;
  while(fgets(line, sizeof(line), input_file) != NULL)/*Reading a line from the file into a character array*/
  {
    num_line++;
    ptr=line;/*Pointer to the row so we can walk the row*/
    skip_whitespaces(&ptr);
    check_line_ptr = strchr(line, '\n');/*Search for a line break*/
    /* Calculate text length up to the newline, or full length if no newline is in the buffer */
    text_len = check_line_ptr ? (int)(check_line_ptr - line) : (int)strlen(line);
    is_too_long = (text_len > 80);/* Flag to check if the line length exceeds the 80-character limit */
    
    /* If no newline was found in the buffer, check the next character in the file */
    if (!is_too_long && check_line_ptr == NULL)
    {
      next_char = fgetc(input_file);
      if (next_char != EOF)
      {
        ungetc(next_char, input_file); /* Push back the character to the stream */
        if (next_char == '\n')
        {
          fgetc(input_file); /* Consume the extra newline character */
        }
        else
        {
          is_too_long = 1; /* Mark as too long since it exceeds 80 chars without a newline */
        }
      }
    }
    /* Handle lines that exceed the maximum allowed length */
    if(is_too_long)
    {
      printf("Error in file %s at line number %d: There are more than 80 characters.\n", file_name, num_line);
      error_found = 1;
        /* Flush and discard the remaining characters of the current line from the file stream */
        while ((ch = fgetc(input_file)) != '\n' && ch != EOF);
        if (current_macro)
        {
            continue;
        }
    }
    if(is_mcro)/*If the current word in the line declares the start of a macro construction*/
    {
      if (check_mcroend(ptr))/*When we have definitely reached the end of the macro*/
      {
        ptr += 7;/*Pointer promotion after the word "mcroend"*/
        if(check_extra_char(ptr))/*If there are extra characters after the word mcroend*/
        {
          printf("Error in file %s at line %d: There are extraneous characters on the macro end line\n",file_name,num_line);
          is_mcro=0;
          error_found=1;
          continue;
        }
        else
        {
          is_mcro = 0;/*Reset the auxiliary variables for macro construction*/
          current_macro = NULL;
        }
      }
      else/*When we are in the middle of lines of macro code*/
      {
        add_line_to_macro(current_macro, line);/*adds the command line to the macro builder*/
      }
      continue;/*After updating a line or after the end of a macro, return to recording another line from the input.*/
    }      
    if(white_char(&ptr))/*Advance the pointer to the first non-whitespace character*/
    {/*With the function returning 1, you need to move on to the next line.*/
      fprintf(output_file, "%s", line);/*Printing the line of code as it was captured to the output file*/
      continue;
    }       
    if(check_mcro(ptr)==1)/*If there is a declaration word on a macro*/
    {
      ptr+=4;/*Advance ptr to point to the next character after the macro declaration word*/
      white_char(&ptr);/*Skip white characters*/
      len=0;
      /* Validate macro naming convention rules */
      switch(keep_mcro_name(ptr, len, macro_name))
      {
        case MISSING_MACRO_NAME:
          printf("Error in file %s at line %d: Missing macro name.\n", file_name, num_line);
          is_mcro = 0; /* Reset macro read mode */      
          error_found = 1;/* Marking that an error was found in the file */  
          continue;
        case LONGER_MACRO:
          printf("Error in file %s at line %d: The macro name is longer than 31 characters.\n",file_name,num_line);/*Print an error message*/
          is_mcro=0;/*Reset macro save mode*/
          error_found=1;/*Report an error*/
          continue;
        case WRONG_FIRST_CHAR:
          printf("Error in file %s at line %d: Invalid macro name: first character is not an alphabetic letter\n",file_name,num_line);/*Print an error message*/
          is_mcro=0;/*Reset macro save mode*/
          error_found=1;/*Report an error*/
          continue;
        case FOREIGN_CHAR:
          printf("Error in file %s at line %d: The macro name has foreign characters that are not numbers or letters.\n",file_name,num_line);/*Print an error message*/
          is_mcro=0;/*Reset macro save mode*/
          error_found=1;/*Report an error*/
          continue;
        default:
          break;
      }
      if(check_used_name(macro_name)==1)/*Check if the macro name is not a reserved name*/
      {
        printf("Error in file %s at line %d: Macro name '%s' is a reserved keyword\n",file_name,num_line,macro_name);/*Print an error message*/
        is_mcro=0;/*Reset macro save mode*/
        error_found=1;/*Report an error*/
        continue;
      }
      if(check_used_macro(macro_name,macro_table)==1)/*Checking if the macro name is not the name of an existing macro*/
      {
        printf("Error in file %s at line %d: Macro name '%s' The macro name is already used by another macro.\n",file_name,num_line,macro_name);/*Print an error message*/
        is_mcro=0;/*Reset macro save mode*/
        error_found=1;/*Report an error*/
        continue;
      }
      ptr += strlen(macro_name);/*Promote the pointer after the macro name*/
      if(check_extra_char(ptr))/*Check for extra characters after macro declearation*/
      {
        printf("Error in file %s at line %d: There are extraneous characters after a macro declaration\n",file_name, num_line);/*Print an error message*/
        is_mcro=0;/*Reset macro save mode*/
        error_found=1;/*Report an error*/
        continue;
      }
      /* Register new macro entry into table and activate macro recording mode */
      current_macro = add_macro_to_table(&macro_table, macro_name);/*Add the new macro to the macro table.*/
      is_mcro=1;/*Turning on read mode to read lines of code from a macro*/
      continue;/*Continue reading lines from the input*/
    }
    else/*If this is a line not from a macro*/
    {
      get_first_word(ptr,first_word);/*Keep the first word in a line*/
      found = find_macro(macro_table, first_word);/*Checking if there is a macro call*/
      if (found != NULL)/*If a macro call is found*/
      {
        after_macro_ptr = ptr + strlen(first_word);/*Promotes an auxiliary pointer beyond the macro name found in the line*/
        if(check_extra_char(after_macro_ptr))/*Check that there are no unnecessary characters in the line after the macro name.*/
        {
          printf("Error in file %s at line %d: There are extraneous characters after the macro name\n",file_name, num_line);/*Print an error message*/
          error_found=1;/*Report an error*/
          continue;
        }
        curr_line = found->lines_head;/*Gets the first line of code of the macro.*/
        while (curr_line != NULL)/*Print the macro content instead of its name in the output file*/
        {
          fprintf(output_file, "%s", curr_line->line_content);/*Printing the line of code for input to the output line*/
          curr_line = curr_line->next;/*Advance to the next line of code*/
        }
        continue;
      }
      else
      {
        fprintf(output_file, "%s", line);/*Printing the line of code as it was captured to the output file*/
      }
    }
  }
  fclose(output_file);/* Close the file after writing */
  if (error_found)/*In case of error, no output file is printed.*/
  {/*Freeing memory and closing files*/
      free_macro_table(macro_table);/*Clearing the macro table from memory*/
      *macro_table_out = NULL;
      return 0; 
  }  
  *macro_table_out = macro_table;
  return 1; 
}/*end of preassembler*/
