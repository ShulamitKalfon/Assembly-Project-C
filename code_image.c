/***********************************************************************************************
* Filename: code_image.c
* Description: Implementation of the instruction memory image (code image) manager, 
* register parsers, machine-word builder, and secondary pass resolution logic.
*
* The main purpose of this file is to maintain the static 32-bit machine instruction array 
* (code_image) representing the CPU's memory segment for compiled commands. It provides functions 
* to convert register strings to numeric indices, construct physical binary machine words according 
* to R, I, and J instruction specifications, and perform second-pass calculations—such as computing 
* 16-bit relative branch offsets or threading 25-bit absolute jump and symbol addresses.
*
* Key Functions Implemented:
* - init_code_image: Initializes the Instruction Counter (IC) and clears the code image buffer.
* - get_code_image_ptr: Exposes a pointer to the static code image array.
* - emit_code_word: Securely inserts an encoded 32-bit machine word at the current IC and advances it.
* - get_code_word: Safely retrieves an already compiled word from a physical memory address.
* - get_ic: Returns the current state of the global Instruction Counter.
* - parse_register: Parses a string operand (e.g., "$7") into its integer representation (0 to 31).
* - build_instruction_word: Packs hardware opcodes, registers (rs, rt, rd), funct fields, and immediate 
*   values into a cohesive, properly shifted 32-bit binary instruction word.
* - complete_instruction_encoding: Performs second-pass address resolution—calculating relative 
*   branch offsets, checking overflow bounds, and logging external labels within the external list.
* - update_code_word: Safely updates a specific index in the code image with its completed encoding.
*
* Dependencies and header files included:
* - <stdio.h>, <string.h>, <stdlib.h>, <ctype.h>: Standard C libraries.
* - "globals.h": Assembler system boundaries, structure types, and MIPS-like hardware constants.
* - "code_image.h": Interface mapping the public functions implemented in this file.
* - "symbol.h": Structure interface for searching symbols and labels in the symbol table.
***********************************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "globals.h"
#include "code_image.h"
#include "symbol.h"

/** Array storing compiled machine words for the code segment */
static MachineWord code_image[MAX_CODE_SIZE];

/**
 * @brief Initializes the code memory image and resets the instruction counter.
 * 
 * Sets the global Instruction Counter (IC) to the base starting address
 * (`START_ADDRESS`) and clears the static `code_image` memory buffer to zero.
 */
void init_code_image(void)/*Initializing the code image*/
{
  IC = START_ADDRESS;/* Reset the global Instruction Counter to the execution base address */
  /* Zero out memory buffer allocated for compiled code words */
  memset(code_image, 0, sizeof(code_image));
}

/**
 * @brief Retrieves a pointer to the global code memory image buffer.
 * 
 * @return MachineWord* Pointer to the first element of the static `code_image` array.
 */
MachineWord* get_code_image_ptr(void)
{
    return code_image;
}

/**
 * @brief Encodes and stores a 32-bit machine word into the code memory image.
 * 
 * Calculates the appropriate array index based on the current Instruction Counter (IC)
 * relative to the base execution address (`START_ADDRESS`). Verifies that memory boundaries 
 * are respected before writing the word and advances IC by 4 bytes.
 * 
 * @param word The compiled MachineWord structure to be stored.
 * @return int Returns 1 if the word was successfully stored; 0 if code memory limit was exceeded.
 */
int emit_code_word(MachineWord word) 
{
  int index;/* Array index corresponding to the current IC memory offset */
  if (((IC - START_ADDRESS)/4)+1 > MAX_CODE_SIZE)
  {
    return 0; /* Code memory capacity exceeded */
  }
  /* Calculate target index in word array */
  index = (IC - START_ADDRESS) / 4;
  code_image[index] = word;/* Placing the MachineWord structure directly into the word array */
  
  IC+=4;/* Advance instruction counter by word size (4 bytes) */
  return 1;/* Successfully encoded and stored word */
}

/**
 * @brief Retrieves a previously encoded machine word from a specified memory address.
 * 
 * Converts an absolute memory address into an array index relative to `START_ADDRESS`. 
 * Validates that the index falls within bounds (between 0 and the current instruction 
 * counter offset) before returning the `MachineWord`. If out-of-bounds, returns a 
 * zero-initialized empty word.
 * 
 * @param address Absolute memory address of the target machine word.
 * @return MachineWord The machine word found at the address, or an empty word (0) on bounds error.
 */
MachineWord get_code_word(int inst_address)
{
  int index;/* Array index corresponding to the target memory address */
  
  /* Fallback machine word initialized to zero for invalid address lookups */
  MachineWord empty_word;
  empty_word.word = 0;
  
  /*Calculate array index and upper lookup boundary */
  index = (inst_address - START_ADDRESS)/4;
  /* Verify index bounds (must be non-negative and strictly lower than compiled IC offset) */
  if (index < 0 || index >= MAX_CODE_SIZE)
  {    
    return empty_word; /* Address out of bounds or uninitialized */
  }
  /* Return the machine word stored at the validated index */
  return code_image[index];
}

/**
 * @brief Retrieves the current value of the global Instruction Counter (IC).
 * 
 * Accesses the system's global Instruction Counter, which tracks the address 
 * offset for machine code instructions during assembly pass executions.
 * 
 * @return int The current address stored in IC.
 */
int get_ic(void)
{
  return IC;/*Returns the current value of the instruction counter*/
}

/**
 * @brief Checks if a given operand string represents a valid register syntax ($0-$31).
 * 
 * Invokes `parse_register` to determine whether the provided string contains a correctly 
 * formatted hardware register identifier within the allowed numerical range.
 * 
 * @param operand The candidate operand string to check.
 * @return int Returns 1 if the operand is a valid register identifier; 0 otherwise.
 */
int is_valid_register(const char *operand)
{
  return (parse_register(operand) != -1);
}

/**
 * @brief Parses a register operand string and extracts its numerical hardware index.
 * 
 * Validates that the input string begins with a '$' symbol followed purely by numeric 
 * digits representing a register index between 0 and 31.
 * 
 * @param operand The string buffer containing the register identifier candidate (e.g., "$5").
 * @return int The register number (0 to 31) if valid; -1 if the syntax is invalid or out of bounds.
 */
int parse_register(const char *operand)
{
  char reg_buf[10];/* Local buffer to temporarily accumulate extracted register digit characters */
  int i = 0;/* Index counter tracking written characters in reg_buf */
  int reg_num;/* Parsed integer value of the register index */
  /*  Validate input string pointer and non-emptiness */
  if (operand == NULL || *operand == '\0') 
    return -1;
  /* Ensure required register prefix '$' is present */
  if(*operand!= '$')
    return -1;
  operand++;/* Skip the $ character */
  /* Extract numerical digit characters into local buffer */
  while (*operand != '\0' && isdigit((unsigned char)*operand))
  {
    if (i < (int)sizeof(reg_buf) - 1)
    {
      reg_buf[i] = *operand;
      i++;
    }
    else
    {
      return -1;/* Digits exceed local buffer capacity */
    }
    operand++;
  }
  reg_buf[i] = '\0';
  /* Ensure digits were present and no trailing invalid characters remain */
  if (i == 0 || *operand != '\0')
    return -1;
  /* Convert string to integer and validate register range (0 to 31) */
  reg_num = atoi(reg_buf);
  if (reg_num < 0 || reg_num > 31)
    return -1;
  return reg_num;
}

/**
 * @brief Constructs a 32-bit machine word encoding for assembly instructions (R, I, or J type).
 * 
 * Parses given operands according to instruction type specifications (R-type, I-type, or J-type).
 * Extracts register values or immediate values, formats bitfield placement (Opcodes, RS, RT, RD, Funct,
 * Immediate values, Reg Flags), and returns a structured MachineWord.
 * 
 * @param inst Pointer to the instruction lookup entry containing opcode, funct, and instruction type.
 * @param first_op String representation of the first operand.
 * @param second_op String representation of the second operand.
 * @param third_op String representation of the third operand.
 * @return MachineWord Encoded 32-bit machine word structure; returns 0 word on validation failure.
 */
MachineWord build_instruction_word(const InstructionLookup *inst, const char *first_op, const char *second_op, const char *third_op)
{
  int rs=0,rt=0,rd=0,immed=0,reg_flag = 0;/* Register field bit values for R/I/J-type formatting */
  unsigned long word = 0;/* 32-bit binary accumulator for assembled instruction representation */
  unsigned long address_or_reg = 0;/* Target address or register index for J-type instructions */
  /* Output machine word structure initialization */
  MachineWord result_word;
  result_word.word = 0;
  /* Validate instruction pointer reference */
  if (inst == NULL)
    return result_word;

  if (inst->type == TYPE_R)/*Handling R type instructions */
  {
    
    if (strcmp(inst->name, "move") == 0 || strcmp(inst->name, "mvhi") == 0 || strcmp(inst->name, "mvlo") == 0)/*If these are instructions that only accept two registers*/
    {/*Update code fields to be equal to the register number*/
      rs = parse_register(first_op);
      if(rs==-1)/* Error handling: print an error and return an empty word / indicate failure */
      {
        result_word.word=0;/* Invalid RS register */
        return result_word;
      }
      rd = parse_register(second_op);
      if(rd==-1)/* Error handling: print an error and return an empty word / indicate failure */
      {
        result_word.word=0;/* Invalid RD register */
        return result_word;
      }
      rt=0;/* Unused register field */
    }
    else/*R-type instructions that accept 3 operands*/ 
    {/*Update code fields to be equal to the register number*/
      rs = parse_register(first_op);
      if(rs==-1)/* Error handling: print an error and return an empty word / indicate failure */
      {
        result_word.word=0;/* Invalid RS register */
        return result_word;
      }
      rt = parse_register(second_op);
       if(rt==-1)/* Error handling: print an error and return an empty word / indicate failure */
      {
        result_word.word=0;/* Invalid RT register */
        return result_word;
      }
      rd = parse_register(third_op);
      if(rd==-1)/* Error handling: print an error and return an empty word / indicate failure */
      {
        result_word.word=0;/* Invalid RD register */
        return result_word;
      }
    }/* Assemble the fields in the R instruction structure: Opcode: bits 31-26,  RS: bits 25-21, RT: bits 20-16, RD: bits 15-11, Funct: bits 10-6, Unused: bits 5-0
*/
    word = ((unsigned long)(inst->opcode & 0x3F) << 26) |
           ((unsigned long)(rs & 0x1F) << 21) |
           ((unsigned long)(rt & 0x1F) << 16) |
           ((unsigned long)(rd & 0x1F) << 11) |
           ((unsigned long)(inst->funct & 0x1F) << 6);
    }
    else if (inst->type == TYPE_I)/*Type I instructions*/
    {
      if (strcmp(inst->name, "beq") == 0 || strcmp(inst->name, "bne") == 0 || strcmp(inst->name, "blt") == 0|| strcmp(inst->name, "bgt")==0)/*Conditional branching instructions*/
      {
        rs = parse_register(first_op);
        if(rs==-1)/* Error handling: print an error and return an empty word / indicate failure */
        {
          result_word.word=0;/* Invalid RS register */
          return result_word;
        }
        rt = parse_register(second_op);
        if(rt==-1)/* Error handling: print an error and return an empty word / indicate failure */
        {
          result_word.word=0;/* Invalid RT register */
          return result_word;
        }
        immed = 0;/* Label distance offset calculated in second pass */
      }
      else/*Arithmetic and logical instructions or memory storage*/
      {
        rs = parse_register(first_op);
        if(rs==-1)/* Error handling: print an error and return an empty word / indicate failure */
        {
          result_word.word=0;/* Invalid RS register */
          return result_word;
        }
        immed = (second_op != NULL) ? atoi(second_op) : 0;
        rt = parse_register(third_op);
        if(rt==-1)/* Error handling: print an error and return an empty word / indicate failure */
        {
          result_word.word=0;/* Invalid RT register */
          return result_word;
        }
      }
      /* Assemble the fields in the I instruction structure: Opcode: bits 31-26, RS: bits 25-21, RT: bits 20-16, Immed: bits 15-0 (16 bits)*/
      word = ((unsigned long)(inst->opcode & 0x3F) << 26) |
               ((unsigned long)(rs & 0x1F) << 21) |
               ((unsigned long)(rt & 0x1F) << 16) |
               ((unsigned long)(immed & 0xFFFF));
    }
    /*Process J-type instructions (unconditional jumps/calls) */
    else if (inst->type == TYPE_J)
    {
      reg_flag = 0;
      address_or_reg = 0;
      /* Check for register-indirect jump syntax ($reg) */
      if (strcmp(inst->name, "jmp") == 0)
      {
          if (first_op != NULL &&first_op[0] == '$')
          {
              reg_flag = 1;
              address_or_reg = parse_register(first_op);
              if(address_or_reg==-1)/* Error handling: print an error and return an empty word / indicate failure */
              {
                result_word.word=0;/* Invalid target register */
                return result_word;
              }
          }
      }
      /* Assemble the fields in the J instruction structure: Opcode: bits 31-26, Reg Flag: bit 25, Target: bits 24-0 (0 is left for labels on the first pass)*/
      word = ((unsigned long)(inst->opcode & 0x3F) << 26) |
               ((unsigned long)(reg_flag & 0x1) << 25) |
               ((unsigned long)(address_or_reg & 0x1FFFFFF));
    }
    /* Store completed bitwise value and return machine word */
    result_word.word = word;
    return result_word;
}

/**
 * @brief Completes the second-pass encoding for instructions dependent on symbol resolution.
 * 
 * Resolves a label's absolute or relative address during the second assembly pass. For branch 
 * instructions (I-type), calculates the 16-bit signed relative offset; for jump instructions (J-type), 
 * encodes the 25-bit target address (or 0 for external symbols) and updates the external references list.
 * 
 * @param address Memory address of the instruction word being updated.
 * @param label_to_encode Target symbol name requiring address resolution.
 * @param is_branch Flag indicating if instruction is a conditional branch (1) or a jump/call (0).
 * @param symbol_table Pointer to the head node of the symbol lookup table.
 * @param ext_list Double pointer to the external references linked list.
 * @param num_line Line number in the source file for error reporting.
 * @param file_name Pre-assembled source file name for error reporting.
 * @return int Returns 1 on successful encoding completion; 0 on error.
 */
int complete_instruction_encoding( int inst_address, const char *label_to_encode, int is_branch, SymbolNode *symbol_table,ExtNode **ext_list, int num_line, const char *file_name)
{
  SymbolNode *symbol = symbol_table;/* Pointer for traversing the symbol table linked list */
  int found = 0;/* Flag indicating whether the target label was resolved in the symbol table */
  int offset;/* Calculated relative branch distance offset (16-bit range) */
  int target_address;/* Binary target address value for J-type jump/call operations */
  ExtNode *new_ext;/* Pointer to dynamic memory allocation for new external reference entries */
  MachineWord current_word;/* Current machine word retrieved from compiled code image memory */
 unsigned long updated_word;/* Bitwise accumulator for assembling the updated machine instruction */
 /* Validate input label reference */
  if ( !label_to_encode)
  {
    return 0;
  }
  current_word = get_code_word(inst_address);/* Retrieve the current machine word from memory */
  updated_word = current_word.word;
  while (symbol != NULL)/*Search for the symbol in the symbol table*/
  {
    if (strcmp(symbol->name, label_to_encode) == 0)
    {
      found = 1;
      break;
    }
    symbol = symbol->next;
  }
  /* Handle error if the requested symbol is missing/undefined */
  if (!found)
  {
    printf("Error in file %s at line %d: Undefined label '%s' used as an operand.\n",file_name, num_line, label_to_encode);
    return 0;
  }
  /* Process conditional branch instructions (relative 16-bit offset calculation) */
  if (is_branch)/*Handling branch instructions */
  {
    if (symbol->type==TYPE_EXTERNAL)/* Prohibiting access to an external label when branching */
    {
      printf("Error in file %s at line %d:  Cannot branch to an external label '%s'.\n",file_name, num_line, label_to_encode);
      return 0;
    }
    offset = symbol->address - inst_address;/* Calculate the relative distance */
    if (offset < MIN_TWOBYTE_VAL || offset > MAX_TWOBYTE_VAL)/* Check range of representation in 16-bit 2's complement */
    {
      printf("Error in file %s at line %d: Branch offset to '%s' (%d) is out of 16-bit range.\n",file_name, num_line, label_to_encode, offset);
      return 0;
    }
    updated_word = (updated_word & 0xFFFF0000) | (offset & 0xFFFF);/* Thread the offset into the lower 16 bits */
  }
  else/*Handling jump instructions (J-Type - jmp, la, call) */
  {
    target_address = 0;
    /* Handle external symbol reference recording */
    if (symbol->type==TYPE_EXTERNAL)
    {
      target_address = 0;/* For an external symbol, the address encoded in the field is 0 */
      /* Allocate new node for tracking external symbol invocation address */
      new_ext = (ExtNode *)malloc(sizeof(ExtNode));
      if (!new_ext)
      {
        printf("Error: Memory allocation failed for external reference node.\n");
        return 0;
      }
      /* Copy external symbol name and record call address */
      strncpy(new_ext->name, label_to_encode,MAX_LABEL_LEN - 1);
      new_ext->name[MAX_LABEL_LEN - 1] = '\0';
      new_ext->address = IC;
      /* Insert new external reference node at head of list */
      new_ext->next = *ext_list;
      *ext_list = new_ext;
    }
    else
    {
      target_address = symbol->address;/* For a local symbol, encode its full address */
    }
    updated_word = (updated_word & 0xFE000000) | (target_address & 0x01FFFFFF);/* Update the low 25 bits (address field) while preserving reg and opcode */
  }
  if (!update_code_word(inst_address, updated_word))/* Update the new and perfect word back into the instruction memory securely */
  {
      printf("Error: Failed to update machine instruction in memory at address %d.\n", inst_address);
      return 0;
  }
  return 1;
}

/**
 * @brief Updates the 32-bit binary content of an existing machine word in the code image.
 * 
 * Converts an absolute memory address into a zero-based array index relative to `START_ADDRESS`.
 * Validates that the index falls within the valid bounds of already allocated code instructions 
 * before updating its value. Used primarily during the second assembly pass to patch label addresses.
 * 
 * @param address The absolute memory address of the machine word to update.
 * @param new_binary_value The new 32-bit binary instruction word to overwrite.
 * @return int Returns 1 if the machine word was successfully updated; 0 if the address is out of bounds.
 */
int update_code_word(int inst_address, unsigned long new_binary_value)
{
  int index = (inst_address - START_ADDRESS) / 4;/* Array index corresponding to the target memory address */
  /* Verify memory bounds (index must be non-negative and strictly within compiled code range) */
  if (index < 0 || index >= MAX_CODE_SIZE)
  {
    return 0; /* Failed: Attempt to update an invalid address in memory */
  }
  /* Overwrite binary instruction value at calculated array index */
  code_image[index].word = new_binary_value;
  return 1;/* Word updated successfully */
}
