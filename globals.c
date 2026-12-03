/***********************************************************************************************
* Filename: globals.c
* Description: Core source file allocating and defining the global state, CPU register maps,
* reserved language keywords, and the processor's static instruction translation lookup table.
*
* The main purpose of this file is to allocate the static translation metadata and global counters 
* of the assembler. This includes initializing the Instruction Counter (IC) and Data Counter (DC) [9],
* allocating the literal string arrays mapping legal registers and reserved keywords [5, 16],
* and configuring the static instruction_table which contains hardware opcodes, function codes,
* and type attributes for all 27 supported MIPS-like machine instructions [1, 20].
*
* Key Data Arrays & Variables Defined:
* - IC: Instruction Counter initialized to START_ADDRESS (100) to track instruction offsets [8, 9].
* - DC: Data Counter initialized to 0 tracking accumulated data segments [9].
* - REGISTERS[]: Static string map containing the 32 general-purpose CPU registers ($0 to $31) [5].
* - INSTRUCTIONS[]: Static table cataloging the mnemonics of all 27 assembly operation keywords [1, 20].
* - RESERVE_WORDS[]: Map of keywords reserved by data directives and macro stages [16-18, 21].
* - instruction_table[]: Complete processor translation matrix mapping mnemonics to physical 
*   opcodes, funct values, and structural type formats (R, I, or J) [1, 20, 22, 23].
*
* Dependencies and header files included:
* - <stddef.h>: For standard helper definitions and null-pointers.
* - "globals.h": Core definitions and structure layouts used to define tables in this module.
***********************************************************************************************/

#include <stddef.h>
#include "globals.h"

/**
 * @file globals.c
 * @brief Global variables and instruction lookup tables for the assembler.
 * 
 * Defines global instruction counters (IC and DC), lookup arrays for hardware registers,
 * assembly instructions, reserved language keywords, and the static lookup table mapping 
 * mnemonics to their respective opcodes, funct values, and instruction types.
 */
 
int IC = START_ADDRESS;/* Instruction Counter tracking execution address in memory, initialized to load address */
int DC = 0;/* Data Counter tracking bytes allocated in data memory */

/**
 * Null-terminated array of 32 general-purpose CPU register names ($0 to $31).
 */
const char *REGISTERS[] = {
  "$0",  "$1",  "$2",  "$3",  "$4",  "$5",  "$6",  "$7",
  "$8",  "$9",  "$10", "$11", "$12", "$13", "$14", "$15",
  "$16", "$17", "$18", "$19", "$20", "$21", "$22", "$23",
  "$24", "$25", "$26", "$27", "$28", "$29", "$30", "$31",
  NULL
};

/**
 * Null-terminated array listing all 27 supported instruction mnemonics.
 */
const char *INSTRUCTIONS[] = {
    "add",  "sub",  "and",  "or",   "nor",  "move", "mvhi", "mvlo",
    "addi", "subi", "andi", "ori",  "nori", "bne",  "beq",  "blt",
    "bgt",  "lb",   "sb",   "lw",   "sw",   "lh",   "sh",   "jmp",
    "la",   "call", "hlt",
    NULL
};

/**
 * Null-terminated array of reserved assembly directives and macro management keywords.
 */
const char *RESERVE_WORDS[] = {
    ".db", ".dh", ".dw", ".asciz", ".entry", ".extern","db","dh","dw","asciz","entry","extern",
    "mcro", "mcroend",
    NULL
};

/**
 * Master lookup table mapping assembly instruction mnemonics to their binary representation:
 * Opcode, Funct field (for R-type arithmetic/logical operations), and Instruction Format Category (R, I, J).
 */
const InstructionLookup instruction_table[] = {
    /* R-type Instructions */
    {"add",  0, 1, TYPE_R},
    {"sub",  0, 2, TYPE_R},
    {"and",  0, 3, TYPE_R},
    {"or",   0, 4, TYPE_R},
    {"nor",  0, 5, TYPE_R},
    {"move", 1, 1, TYPE_R},
    {"mvhi", 1, 2, TYPE_R},
    {"mvlo", 1, 3, TYPE_R},

    /* I-type Instructions */
    {"addi", 10, 0, TYPE_I},
    {"subi", 11, 0, TYPE_I},
    {"andi", 12, 0, TYPE_I},
    {"ori",  13, 0, TYPE_I},
    {"nori", 14, 0, TYPE_I},
    {"bne",  15, 0, TYPE_I},
    {"beq",  16, 0, TYPE_I},
    {"blt",  17, 0, TYPE_I},
    {"bgt",  18, 0, TYPE_I},
    {"lb",   19, 0, TYPE_I},
    {"sb",   20, 0, TYPE_I},
    {"lw",   21, 0, TYPE_I},
    {"sw",   22, 0, TYPE_I},
    {"lh",   23, 0, TYPE_I},
    {"sh",   24, 0, TYPE_I},

    /* J-type Instructions */
    {"jmp",  30, 0, TYPE_J},
    {"la",   31, 0, TYPE_J},
    {"call", 32, 0, TYPE_J},
    {"hlt",  63, 0, TYPE_J}
};
/* Total count of defined instructions in the static lookup table */
const int INSTRUCTION_COUNT = sizeof(instruction_table) / sizeof(instruction_table[0]);
