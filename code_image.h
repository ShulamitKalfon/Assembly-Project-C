/***********************************************************************************************
* Filename: code_image.h
* Description: Header file that centralizes the structures, public interfaces, and function 
* prototypes for building, updating, and managing the compiled machine instruction image.
*
* The main function of this file is to define the MachineWord struct (wrapping 32-bit binary 
* operations) and expose public operations that run across both pass stages—including preliminary 
* instruction word assembly, register indexing, instruction tracking, and second-pass relocations.
*
* Key Macro Definitions:
* - MAX_CODE_SIZE (4096): The maximum size (in bytes/words) allowed for the compiled instruction section.
*
* Dependencies and header files included:
* - "globals.h": Core structures and type definitions (including SymbolNode, ExtNode, and InstructionLookup).
***********************************************************************************************/

#ifndef CODE_IMAGE_H
#define CODE_IMAGE_H

#define MAX_CODE_SIZE 4096

/**
 * @brief Represents a single 32-bit machine instruction or data word.
 */
typedef struct {
    unsigned int word;
} MachineWord;

/**
 * @brief Resets the instruction counter (IC) and clears the code memory image.
 */
void init_code_image(void);

/**
 * @brief Retrieves a pointer to the internal code image memory array.
 * 
 * @return MachineWord* Pointer to the code_image buffer.
 */
MachineWord* get_code_image_ptr(void);

/**
 * @brief Parses a string representing a register (e.g., "$5") and returns its numeric index.
 * 
 * @param operand String representation of the register.
 * @return int Register number (0-31), or -1 if invalid/malformed.
 */
int parse_register(const char *operand);

/**
 * @brief Checks if a string represents a valid register identifier.
 * 
 * @param operand String operand to inspect.
 * @return int 1 if valid register, 0 otherwise.
 */
int is_valid_register(const char *operand);

/**
 * @brief Appends a new encoded 32-bit machine word to the code image array at the current IC.
 * 
 * @param word MachineWord structure containing the 32-bit encoding.
 * @return int 1 on successful emission, 0 if code memory overflow occurs.
 */
int emit_code_word(MachineWord word);

/**
 * @brief Fetches a previously encoded machine word from a specific memory address.
 * 
 * @param address Memory address to retrieve from.
 * @return MachineWord Machine word at the specified address, or an empty word (0) if address is out of bounds.
 */
MachineWord get_code_word(int inst_address);

/**
 * @brief Constructs the initial 32-bit machine word for R, I, or J instruction types.
 * 
 * Fields requiring label resolution (such as branch targets or jump labels) are initialized 
 * with placeholder zero values to be resolved during the second pass.
 * 
 * @param inst Pointer to the lookup entry containing instruction specifications (opcode, funct, type).
 * @param first_op String representing the first operand (can be NULL).
 * @param second_op String representing the second operand (can be NULL).
 * @param third_op String representing the third operand (can be NULL).
 * @return MachineWord The constructed 32-bit instruction word.
 */
MachineWord build_instruction_word(const InstructionLookup *inst, const char *first_op, const char *second_op, const char *third_op);

/**
 * @brief Completes second-pass encoding for instructions containing unresolved label references.
 * 
 * Resolves local and external symbol addresses for J-type instructions and calculates 
 * relative PC offsets for I-type branch instructions. Updates external symbol reference list if applicable.
 * 
 * @param address Memory address of the instruction word to complete.
 * @param label_to_encode Target symbol name.
 * @param is_branch Boolean flag (1 if branch instruction, 0 if jump/call instruction).
 * @param symbol_table Pointer to the head of the symbol table list.
 * @param ext_list Double pointer to the head of the external references list.
 * @param num_line Line number in the source file for error reporting.
 * @param file_name File name string for error reporting.
 * @return int 1 on successful encoding, 0 on failure (e.g., symbol not found or offset out of range).
 */
int complete_instruction_encoding( int inst_address, const char *label_to_encode, int is_branch, SymbolNode *symbol_table,ExtNode **ext_list, int num_line, const char *file_name);

/**
 * @brief Retrieves the current value of the Instruction Counter (IC).
 * 
 * @return int Current IC address value.
 */
int get_ic(void);

/**
 * @brief Updates an existing machine word in the code image array at a specific memory address.
 * 
 * @param address Target memory address to update.
 * @param new_binary_value New 32-bit unsigned long value to write.
 * @return int 1 on success, 0 if the address is out of valid memory bounds.
 */
int update_code_word(int inst_address, unsigned long new_binary_value);



#endif/* CODE_IMAGE_H */
