/*************************************************************************************
* Open University - Systems Programming Laboratory (20465)
* Final Project: Development of a Two-Pass Assembler for an Imaginary Processor (MIPS-like Architecture)
* Semester: 2026B
* Submission Date: 26.08.2026
*
* Submitters' Details:
* Full Name:shulamit kalfon | ID: 216329912 
* Academic Supervisor: ester septimus
*
* Project Description and Architectural Structure:
* This software implements a full assembler that translates assembly language source files into binary machine code.
* Processing is performed in a modular pipeline divided into three main stages:
* 1. Pre-assembler stage: scanning the original '.as' file, deploying macros
* and creating an extended source file '.am'.
* 2. First Pass: Building the symbol table, decoding and allocating memory
* for instructions (Data Image) and code instructions (Code Image), and updating counters (IC, DC).
* 3. Second Pass: Completing the encoding of the operand addresses and relative jump addresses,
* and creating the final output files (.ob, .ext, .ent) if no syntax errors were detected.
*
* Compilation and runtime requirements:
* The code is written in accordance with the strict ANSI C (C90) standard and without the use of external libraries other than the standard ones.
* Recommended compilation command: gcc -Wall -ansi -pedantic -g *.c -o assembler -lm
*************************************************************************************/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "globals.h"
#include "utils.h"
#include "preassemblerfunc.h"
#include "firstpassfunc.h"
#include "secondpassfunc.h"
#include "preassembler.h"
#include "firstpass.h"
#include "secondpass.h"
#include "data_image.h"
#include "code_image.h"
#include "symbol.h"

/**
 * @brief Main execution function for processing source assembly files (.as).
 * 
 * @param argc The count of command line arguments.
 * @param argv Array of command line arguments representing input file paths.
 * @return int Returns 0 on successful compilation of all files, or 1 if errors occurred.
 */
int main(int argc, char *argv[])
{
  
  int i;
  int check_as;
  int error_found=0;/* Global failure flag across all processed files */
  FILE *as_file;/* Pointer to the original source file (.as) */
  FILE *am_file; /* Pointer to the post-macro expanded file (.am) */
  char *am_filename;/* Dynamically allocated string for the .am filename */
    
  
  MacroNode *macro_table;/* Holds definitions of parsed macros*/
  SymbolNode *symbol_table;/* Symbol Table containing labels and attributes*/
  DataNode *data_head;/* Linked list representing the compiled Data Image*/
  ExtNode *ext_list;/* List logging references to external labels (.ext)*/
  if(argc<2)
  {/*If fewer than two arguments were received*/
    fprintf(stderr, "Error: No input files provided.\n");/*Prints an error message.*/
    return 1;/*The program returns 1*/
  }
  for (i = 1; i < argc; i++) /* Iterate through all file parameters passed in argv */
  {
    /* Reset counters and structures for each independent file */
    IC = START_ADDRESS;
    DC=0;
    as_file = NULL;
    am_file = NULL;
    am_filename = NULL;
    macro_table = NULL;
    symbol_table = NULL;
    data_head = NULL;
    ext_list = NULL;
    init_code_image();
    
    check_as = (int)strlen(argv[i]);/* Verify that the filename ends with the required ".as" extension */
    if(check_as < 3 || strcmp(argv[i] + check_as - 3, ".as") != 0)/*In case a file without an .as extension is received*/
    {
      printf("File name %s without .as extension\n",argv[i]);/*Print an error message*/
      error_found=1;
      continue;/*reading the nest file*/
    }
    /* Open the source file for macro pre-assembler*/
    as_file = fopen(argv[i], "r");
   if (!as_file)/*Checking whether the file was opened successfully and if not printing an error message*/
    {
      printf("Error: The input file could not be opened. %s\n", argv[i]);/*Print error message*/
      error_found=1;
      continue;
    }
    am_filename = malloc(strlen(argv[i]) + 5);/*Allocating memory space for the output file*/
    if(!am_filename)/*malloc success test*/
    {
      printf("Error: Memory allocation failed for output filename\n");/*Prints an error message.*/
      cleanup(as_file,NULL,NULL,NULL,NULL,NULL,NULL);
      error_found=1;
      continue;
    }
    strcpy(am_filename, argv[i]);/*Copies the file name.*/
    am_filename[strlen(argv[i]) - 1] = 'm';/*Creating an output file name with a .am extension*/
    
    /* Stage 1: Pre-assembler phase (Macro expansion) */
    if (!preassembler(as_file, am_filename, argv[i], &macro_table))
    {
      printf("Error in %s file during preassembler parsing.\n",argv[i]);
      remove(am_filename);
      cleanup(as_file, NULL, am_filename, macro_table, symbol_table,data_head,NULL);
      error_found=1;
      continue;
    }
    /* Release file handles from pre-assembler before starting the first pass */
    cleanup(as_file, NULL, NULL, NULL, NULL,NULL,NULL);
    as_file = NULL;
    
    /* Open the newly generated post-macro (.am) file */
    am_file = fopen(am_filename, "r");
    if (!am_file)
    {
      printf( "Error: Could not open file %s\n", am_filename);
      cleanup(NULL, NULL, am_filename, macro_table, symbol_table,NULL,NULL);
      error_found=1;
      continue;
    }
    
    /* Stage 2: First Pass (Symbol mapping and data generation) */
    if (!run_first_pass(am_file,am_filename, macro_table, &symbol_table, &data_head))
    {
      printf("Error in %s during first pass.\n", am_filename);
      cleanup(NULL, am_file, am_filename, macro_table, symbol_table,data_head,NULL);
      error_found=1;
      continue;
    }
    rewind(am_file);/* Reset file position indicator to start of .am file to run the second pass*/
    
    /* Stage 3: Second Pass (Instruction encoding and reference resolution) */
    if(!run_second_pass(am_file,am_filename,macro_table,&symbol_table,&data_head,get_code_image_ptr(), &ext_list))
    {
      printf("Errors found during second pass for %s. Output files will not be created.\n", am_filename);
      error_found=1;
    }
    cleanup(as_file, am_file, am_filename, macro_table, symbol_table, data_head, ext_list);/* Release dynamic allocations and open file pointers for current file cycle */
  }
  if(error_found)
    return 1;
  return 0;
}

