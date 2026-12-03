/***********************************************************************************************
* Filename: secondpassfunc.c
* Description: Implementation of the auxiliary functions, formatting routines, and file 
* writing operations for the second pass of the assembler.
*
* The main purpose of this file is to finalize the translation pipeline and handle the 
* generation of the final output files (.ob, .ext, .ent). During the second pass, it analyzes 
* instruction arguments, resolves remaining local or external label references using the 
* completed symbol table, and formats the consolidated memory images into their respective 
* target specifications.
*
* Key Functions Implemented:
* - parse_instruction_for_second_pass: Determines if a given instruction contains operands 
*   (such as branch/jump labels) that require encoding completion in the second pass.
* - get_label_name: Safely extracts an operand label name from a line pointer while enforcing 
*   strict boundary checks to prevent stack-based buffer overflows.
* - create_filename: Helper function that dynamically allocates memory to construct a filename 
*   with its appropriate extension.
* - write_object_file: Consolidates the code and data images and writes them into the object 
*   file (.ob) in the required decimal address and hexadecimal byte layout.
* - write_entry_file: Scans the symbol table and generates the entry file (.ent) listing all 
*   entry-point labels and their respective relocation addresses.
* - write_extern_file: Generates the external file (.ext) logging all specific instruction addresses 
*   where external symbols were referenced during execution.
* - build_output_files: Orchestrates and dispatches file writing operations for all active 
*   output formats based on program validity and directives.
*
* Dependencies and header files included:
* - <stdio.h>, <stdlib.h>, <string.h>, <ctype.h>: Standard C library headers.
* - "globals.h": Core configuration defining limits (such as sizes), shared types, and constants.
* - "utils.h": General utilities for skipping whitespace and parsing helpers.
* - "data_image.h": Structures and routines representing the accumulated data segment.
* - "code_image.h": Operations to fetch, update, and manipulate machine words in the code segment.
* - "symbol.h": Interface for lookup and management of the assembler's symbol table.
* - "secondpassfunc.h": Header interface mapping the public functions implemented in this file.
***********************************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "globals.h"
#include "utils.h"
#include "data_image.h"
#include "code_image.h"
#include "symbol.h"
#include "secondpassfunc.h"

/**
 * @brief Determines if an instruction requires label address completion in Pass 2.
 * 
 * @param ptr Pointer to the statement line buffer.
 * @param inst_name The extracted opcode/instruction name string.
 * @param label_to_encode Output buffer to store the extracted label name.
 * @param is_branch Output flag set to 1 if the instruction is a branch type.
 * @return int Returns 1 if a target label operand was found for completion; 0 otherwise.
 */
int parse_instruction_for_second_pass(char *ptr,char *inst_name, char *label_to_encode,int *is_branch)
{
  /* Defensive Check: Validate input pointers to prevent Segmentation Faults */
  if (ptr == NULL || inst_name == NULL || label_to_encode == NULL || is_branch == NULL)
  {
    if (is_branch != NULL)
    {
      *is_branch = 0;
    }
    return 0;
  }
  *is_branch = 0;/* Default assumption: instruction is not a conditional branch */
  /*Check for conditional branch instructions */
  if(strcmp(inst_name, "beq") == 0||strcmp(inst_name, "bne") == 0||strcmp(inst_name, "blt") == 0||strcmp(inst_name, "bgt")==0)
  {
    *is_branch = 1;/* Set branch indicator flag */
    ptr+=strlen(inst_name);/* Advance pointer past the instruction mnemonic */
    if(get_label_name(ptr,label_to_encode))/* Extract label operand for distance/offset calculation */
    {
      return 1;/* Target label found */
    }
  }
  /*Check for control flow and address-loading instructions (jmp, la, call) */
  else if(strcmp(inst_name, "jmp") == 0||strcmp(inst_name, "la") == 0||strcmp(inst_name, "call") == 0)/* Checking jump instructions (Jmp / Call / La) */
  {
    ptr+=strlen(inst_name);/* Advance pointer past instruction mnemonic */
    skip_whitespaces(&ptr);
    /* If jmp uses a register operand (prefixed by '$'), no symbol resolution is needed */
    if (strcmp(inst_name, "jmp") == 0 && *ptr == '$')
    {
      return 0;
    }
    /* Extract label operand for address resolution */
    if(get_label_name(ptr,label_to_encode))
    {
      return 1;/*label found in operands */      
    }
  }
  return 0;/* Instruction does not require encoding completion on the second pass */  
}

/**
 * @brief Extracts the label operand token from an instruction line.
 * 
 * @param ptr Pointer to the operand region of the line.
 * @param label_to_encode Output buffer to store the extracted label string.
 * @return int Returns 1 if a label operand was successfully extracted; 0 otherwise.
 */
int get_label_name(char *ptr, char *label_to_encode)
{
  int i=0;/* Index tracking character copy position in output buffer */
  /* Validate input pointers */
  if (ptr == NULL || label_to_encode == NULL)
  {
    if (label_to_encode != NULL)
      label_to_encode[0] = '\0';
    return 0;
  }
  skip_whitespaces(&ptr);/* Skip spaces and tabs to get to the beginning of the operand */
  /*Scan the string buffer for the start of a valid label name */
  while(*ptr!='\n'&&*ptr!='\0')
  {
    /* Label name must start with an alphabetic character */
    if(isalpha((unsigned char)*ptr))
    {
      /* Extract label characters until encountering a delimiter or buffer boundary */
      while(*ptr!='\n'&&*ptr!='\0'&&*ptr!=' '&&*ptr!='\t'&&*ptr!=','&& i < MAX_LABEL_LEN - 1)
      {
        label_to_encode[i++]=*ptr;
        ptr++;
      }
      /*Append null terminator to form a valid C-string */
      label_to_encode[i] = '\0';
      return 1;/* Label extraction successful */
    }
    ptr++;/* Advance pointer if character is not alphabetic */
  }
  return 0;/* No label found in operand string */
}

/**
 * @brief Constructs a file name by appending a specified extension to a base name.
 * 
 * @param base_filename File base path without extension.
 * @param extension Desired extension (e.g., ".ob", ".ent", ".ext").
 * @return char* Dynamically allocated string containing the full filename, or NULL on allocation failure.
 */
char *create_filename(const char *base_filename, const char *extension)
{
  char *new_filename;
  /*  Validate input pointers to prevent undefined behavior */
  if (base_filename == NULL || extension == NULL)
  {
    printf("Error: Invalid null pointer passed to create_filename.\n");
    return NULL;
  }
  /*Allocate dynamic memory for combined string length plus null terminator */
  new_filename = malloc(strlen(base_filename) + strlen(extension) + 1);
  if (!new_filename)/*Verify memory allocation success */
  {
    printf("Error: Memory allocation failed for output filename.\n");
    return NULL;
  }
  /*Copy base filename and concatenate extension string */
  strcpy(new_filename, base_filename);
  strcat(new_filename, extension);
  return new_filename;/* Return pointer to the constructed file name string */
}

/**
 * @brief Writes the final object file (.ob) containing code and data images.
 * 
 * Concatenates the code and data segments in memory, formatting the output into 4-byte 
 * hexadecimal lines tagged with their base-10 memory address (starting at 100).
 * 
 * @param base_filename Base output path.
 * @param code_image Array of encoded machine words.
 * @param ic_size Total instruction byte size.
 * @param data_head Head of data image linked list.
 * @param dc_size Total data byte size.
 * @return int Returns 1 on success; 0 on file creation or allocation failure.
 */
int write_object_file(const char *base_filename, MachineWord *code_image, int ic_size, DataNode *data_head, int dc_size)
{
  char *ob_filename;/* Output filename string pointer for the object file (.ob) */
  FILE *file;/* File handle pointer for writing output */
  int total_bytes = ic_size + dc_size;/* Total memory byte size combining instructions and data */
  int i, j, byte;/* Loop iterators and temporary byte variables */
  unsigned char *combined_image=NULL;/* Dynamically allocated byte array representing combined memory image */
  DataNode *curr;/* Pointer cursor to traverse data linked list nodes */
  int offset;/* Offset tracker for placing data bytes into combined image buffer */
  int num_instructions;/* Calculated count of 32-bit machine instruction words */
  
  /*Validate input base filename */
  if (base_filename == NULL)
  {
    printf("Error: Base filename is NULL.\n");
    return 0;
  }
  ob_filename = create_filename(base_filename, ".ob");/*Create object filename with .ob extension */
  if (!ob_filename)
  {
    printf("Error: Memory allocation failed for object filename.\n");
    return 0;
  }
  file = fopen(ob_filename, "w");/* Open the file for writing */
  if (!file)
  {
    printf("Error: Could not create output file %s\n", ob_filename);
    free(ob_filename);
    return 0;
  }
  fprintf(file, "  %d %d\n", ic_size, dc_size);/*Print the title line with two leading spaces */
  if (total_bytes > 0)
  {
    combined_image = (unsigned char *)calloc(total_bytes, sizeof(unsigned char));/* Using calloc instead of malloc to prevent garbage values ​​*/
    if (!combined_image)
    {
      printf("Error: Memory allocation failed for building combined memory image.\n");
      fclose(file);
      free(ob_filename);
      return 0;
    }
    if (ic_size > 0 && code_image != NULL)/* Copy code image words into byte buffer in Little-Endian order */
    {
      num_instructions = ic_size / 4;
      for (i = 0; i < num_instructions; i++)
      {
        unsigned long word = code_image[i].word;

        combined_image[i * 4 + 0] = (unsigned char)(word & 0xFF);
        combined_image[i * 4 + 1] = (unsigned char)((word >> 8) & 0xFF);
        combined_image[i * 4 + 2] = (unsigned char)((word >> 16) & 0xFF);
        combined_image[i * 4 + 3] = (unsigned char)((word >> 24) & 0xFF);
      }
    }
    if (dc_size > 0 && data_head != NULL)/* Copy the data image from the linked list */
    {
      curr = data_head;
      offset = ic_size;
      while (curr != NULL && offset < total_bytes)
      {
        /* Extract each byte according to variable size specification */
        for (byte = 0; byte < curr->byte_size && offset < total_bytes; byte++)/* Extract all bytes from the data according to byte_size */
        {
          combined_image[offset++] = (unsigned char)((curr->data >> (byte * 8)) & 0xFF);
        }
        curr = curr->next;
      }
    }
  }
  /* Writing the memory image in 4-byte quartets: Due to the Little-Endian method and contiguous concatenation, the 4 bytes are written in the order they appear in memory.*/
  for (i = 0; i < total_bytes; i += 4)
  {
    fprintf(file, "%04d", START_ADDRESS + i);/* Field 1: Memory address in 4 decimal digits */
    for (j = 0; j < 4 && (i + j) < total_bytes; j++)/* Fields 2-5: Up to 4 hexadecimal bytes in two uppercase digits */
    {
      fprintf(file, " %02X", combined_image[i + j]);
    }
    fprintf(file, "\n");
  }
  /* Freeing resources */
  if (combined_image)
  {
    free(combined_image);
  }
  fclose(file);
  free(ob_filename);
  return 1;/* File successfully generated */
}

/**
 * @brief Generates the entries file (.ent) listing entry symbols and addresses.
 * 
 * Skips file creation entirely if no entry directives exist.
 * 
 * @param base_filename Base output path.
 * @param symbol_table Head of the symbol table list.
 * @return int Returns 1 on success (or if no entries exist); 0 on file failure.
 */
int write_entry_file(const char *base_filename, SymbolNode *symbol_table)
{
  SymbolNode *curr = symbol_table;/* Pointer cursor to traverse through the symbol table list */
  int has_entry = 0;/* Flag tracking whether at least one entry symbol exists in the table */
  char *ent_filename=NULL;/* Output filename string pointer for the entry file (.ent) */
  FILE *file;/* File handle pointer for writing output */
  /* Validate input base filename */
  if (base_filename == NULL)
  {
    return 0;
  }
  
  while (curr != NULL)/* Initial check if there is at least one label defined as an entry */
  {
    if (curr->is_entry)
    {
      has_entry = 1;
      break;
    }
    curr = curr->next;
  }
  if (!has_entry) /* If there are no .entry directives, the file will not be created at all */
    return 1;
  /*Create entry filename with .ent extension */
  ent_filename = create_filename(base_filename, ".ent");
  if (!ent_filename)
    return 0;
  /*Open file for writing */
  file = fopen(ent_filename, "w");
  if (!file)
  {
      printf("Error: Could not create output file %s\n", ent_filename);
      free(ent_filename);
      return 0;
  }
  
  curr = symbol_table;/* Print the labels defined as entry: name and address in 4 decimal digits */
  while (curr != NULL)
  {
    if (curr->is_entry)
    {
      fprintf(file, "%s %04d\n", curr->name, curr->address);
    }
    curr = curr->next;
  }
  /*  Close file and release dynamic memory */
  fclose(file);
  free(ent_filename);
  return 1;/* File successfully generated */
}

/**
 * @brief Generates the external reference file (.ext).
 * 
 * Skips file creation entirely if no external labels were referenced.
 * 
 * @param base_filename Base output path.
 * @param ext_list Head of external references list.
 * @return int Returns 1 on success (or if no extern references exist); 0 on file failure.
 */
int write_extern_file(const char *base_filename, ExtNode *ext_list)
{
  ExtNode *curr = ext_list;/* Pointer cursor to traverse through the external references list */
  char *ext_filename;/* Output filename string pointer for the external references file (.ext) */
  FILE *file;/* File handle pointer for writing output */
  
  
  if (ext_list == NULL)/* If the External list is empty, the file will not be created at all */
    return 1;
  /*Create external references filename with .ext extension */
  ext_filename = create_filename(base_filename, ".ext");
  if (!ext_filename) 
    return 0;
  /*Open file for writing */
  file = fopen(ext_filename, "w");
  if (!file)
  {
    printf("Error: Could not create output file %s\n", ext_filename);
    free(ext_filename);
    return 0;
  }
  while (curr != NULL)/* Print each reference to an external label: the label name and the instruction address in 4 digits */
  {
    fprintf(file, "%s %04d\n", curr->name, curr->address);
    curr = curr->next;
  }
  /*Close file and release dynamic memory */
  fclose(file);
  free(ext_filename);
  return 1;/* File successfully generated */
}

/**
 * @brief Master coordinator to generate all binary and output text files.
 * 
 * @param base_filename Source file base path.
 * @param code_image Machine code instructions array.
 * @param ic_size Total instruction count in bytes.
 * @param data_head Head node of data image.
 * @param dc_size Total data count in bytes.
 * @param symbol_table Program symbol table.
 * @param ext_list External references list.
 * @return int Returns 1 if all required output files are written successfully; 0 otherwise.
 */
int build_output_files(const char *base_filename, MachineWord *code_image, int ic_size, DataNode *data_head, int dc_size, SymbolNode *symbol_table, ExtNode *ext_list)
{
  /* Validate input base filename */
  if (base_filename == NULL)
  {
    printf("Error: Base filename is NULL in build_output_files.\n");
    return 0;
  }
  /*Generate the object file (.ob) containing machine code and data image */
  if (!write_object_file(base_filename, code_image, ic_size, data_head, dc_size))
  {
    printf("Error: Failed to write object file for %s\n", base_filename);
    return 0;
  }
  /*Generate the entry symbols file (.ent) if entry directives exist */
  if (!write_entry_file(base_filename, symbol_table))
  {
    printf("Error: Failed to write entry file for %s\n", base_filename);
    return 0;
  }
  /*Generate the external references file (.ext) if external symbols were used */
  if (!write_extern_file(base_filename, ext_list))
  {
    printf("Error: Failed to write external references file for %s\n", base_filename);
    return 0;
  }
  return 1;/* All output files successfully written */
}

    
    
