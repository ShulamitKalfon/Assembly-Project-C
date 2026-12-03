/**
 * @file globals.h
 * @brief Core configuration header file defining global constants, hardware limits,
 *        enums, structures, and external variables for the assembler.
 * 
 * Central data contract of the translation pipeline defining:
 * - Machine instruction representations (R, I, J formats)
 * - Addressing modes bitmasks and symbol metadata types
 * - Data directive classifications (.db, .dh, .dw, .asciz)
 * - Dynamic linked list data structures for macros, symbols, data images, and external references
 * - Value boundary constraints for secure sign-extended 2's complement numeric validation
 */

#ifndef GLOBALS_H
#define GLOBALS_H

#include <stddef.h>

/* Initial decimal load address for compiled code section in memory */
#define START_ADDRESS 100
/* 31 characters allowed for label + '\0' character */
#define MAX_LABEL_LEN 32 
/* 31 characters allowed for macro name + '\0' character */
#define MAX_MCRO_LEN 32
/* Line buffer size matching maximum 80-character assembly line + newline + '\0' */
#define MAX_LINE_LEN 82 
/* Minimum signed 8-bit byte value (-128) */
#define MIN_BYTE_VAL (-128)
/* Maximum signed 8-bit byte value (127) */
#define MAX_BYTE_VAL 127
/* Minimum signed 16-bit half-word value (-32768) */
#define MIN_TWOBYTE_VAL (-32768)
/*Maximum signed 16-bit half-word value (32767) */
#define MAX_TWOBYTE_VAL 32767
/* Minimum signed 32-bit full-word value (-2147483648) */
#define MIN_WORD_VAL (-2147483647L-1L)
/* Maximum signed 32-bit full-word value (2147483647) */
#define MAX_WORD_VAL 2147483647L

/**
 * @brief Bitmask values representing supported CPU addressing modes.
 */
typedef enum {
  MODE_INVALID   = 0,      /**< Invalid or unknown addressing mode */
  MODE_IMMEDIATE = 1 << 0, /**< Immediate addressing */
  MODE_LABEL = 1 << 1, /**< Direct addressing, label*/
  MODE_REGISTER  = 1 << 3 /**< Direct register addressing*/ 
} AddressingMode;

/**
 * @brief Classifications for CPU hardware instruction formats.
 */
typedef enum {
    TYPE_R,/**< Register-type instruction format (Opcode + Registers + Funct) */
    TYPE_I,/**< Immediate-type instruction format (Opcode + Registers + Immediate/Offset) */
    TYPE_J /**< Jump-type instruction format (Opcode + Target Address/Register) */
} InstructionType;

/**
 * @brief Relocatable classification properties for cataloged symbols.
 */
typedef enum {
  TYPE_CODE, /**< Symbol associated with code segment memory address */
  TYPE_DATA, /**< Symbol associated with data segment memory address */
  TYPE_EXTERNAL /**< Symbol declared externally (.extern) */
} SymbolType;

/**
 * @brief Storage directives supported by the assembly language parser.
 */
typedef enum {
  DIR_NONE = 0, /**< Invalid directive keyword or unrecognized syntax */
  DIR_DB, /**< Byte storage directive (8-bit) */
  DIR_DH, /**< Half-word storage directive (16-bit) */
  DIR_DW, /**< Full-word storage directive (32-bit) */
  DIR_ASCIZ/**< Null-terminated ASCII string storage directive */
} DataDirectiveType;

/**
 * @brief Representation of an instruction opcode entry in the static command lookup table.
 */
typedef struct {
  const char *name; /**< Instruction mnemonic string (e.g., "add", "bne") */             
  int opcode; /**< Hardware operational code (6 bits) */              
  int funct; /**< Function code field for R-type instructions (5 bits) */        
  InstructionType type; /**< Hardware format type (TYPE_R, TYPE_I, or TYPE_J) */  
} InstructionLookup;


/**
 * @brief Linked list node representing an entry in the symbol table.
 */
typedef struct SymbolNode {
  char name[MAX_LABEL_LEN];/**< Unique identifier label name */
  int address;/**< Resolved memory address location */
  int is_entry;/**< Flag indicating if symbol is exported as .entry (1 = yes, 0 = no) */
  SymbolType type;/**< Symbol category classification (CODE, DATA, EXTERNAL) */
  struct SymbolNode *next;/**< Pointer to the next node in the symbol linked list */
} SymbolNode;

/**
 * @brief Linked list node representing a single text line stored inside a macro body.
 */
typedef struct MacroLine/*A statement for constructing a linked list where each node is a line of code in a macro*/
{
  char line_content [MAX_LINE_LEN];/**< Raw text contents of the macro line */
  struct MacroLine *next;/**< Pointer to the next line in the macro body */
}MacroLine;

/**
 * @brief Linked list node representing a cataloged macro definition in the macro lookup table.
 */
typedef struct MacroNode/*A statement for constructing a linked list where each node is the name of a macro*/
{
  char name [MAX_MCRO_LEN];/**< Macro invocation name */
  struct MacroLine *lines_head;/**< Head pointer to the first line of the macro body */
  struct MacroLine *lines_tail;/**< Tail pointer to the last line of the macro body */
  struct MacroNode *next;/**< Pointer to the next macro node in the lookup table */
}MacroNode;

/**
 * @brief Linked list node representing a single 32-bit machine word in memory.
 */
typedef struct MachineWordNode {
  unsigned int word;/**< Raw 32-bit compiled binary word value */
  int address;/**< Absolute memory address assigned to this word */
  struct MachineWordNode *next;/**< Pointer to the next word node in memory image */
} MachineWordNode;


/**
 * @brief Linked list node logging references to external symbols for .ext file output.
 */
typedef struct ExtNode {
    char name[MAX_LABEL_LEN];/**< Name of referenced external symbol */
    int address;/**< Exact memory address where external reference was encoded */
    struct ExtNode *next;/**< Pointer to the next node in external references list */
} ExtNode;

extern const char *INSTRUCTIONS[];
extern const char *REGISTERS[];
extern const char *RESERVE_WORDS[];
extern const InstructionLookup instruction_table[];
extern const int INSTRUCTION_COUNT;

extern int IC;/**< Global Instruction Counter */
extern int DC;/**< Global Data Counter */
#endif/*GLOBALS_H*/
