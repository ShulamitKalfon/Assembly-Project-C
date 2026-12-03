/***********************************************************************************************
* Filename: data_image.h
* Description: Header file that centralizes the structures, public interfaces, and function 
* prototypes for building, updating, and managing the compiled data image section.
*
* The main function of this file is to define the structures and expose public operations 
* that handle the allocation, storage, and manipulation of data elements—including numbers, 
* string literals, and array entries—across both pass stages of compilation.
*
* Key Macro Definitions:
* - MAX_DATA_SIZE (4096): The maximum size (in bytes/words) allowed for the data segment image.
*
* Dependencies and header files included:
* - <stdio.h>: Standard I/O operations for error reporting and diagnostics.
* - <stdlib.h>: General utility functions for memory allocation and dynamic structures.
***********************************************************************************************/


#ifndef DATA_IMAGE_H
#define DATA_IMAGE_H
#include <stdio.h>
#include <stdlib.h>
#define MAX_DATA_SIZE 4096

/**
 * @brief Represents a single data allocation entry (byte, half-word, word, or string char) in the data image linked list.
 */
typedef struct DataNode { 
    int address;/**< The relative address (DC value at the time of insertion) */
    unsigned long data;/**< The encoded value (8, 16, or 32 bits) */      
    int byte_size;/**< Size of the data in bytes (1, 2, or 4) */
    struct DataNode *next;/**< Pointer to the next node in the list */
} DataNode;

/**
 * @brief Adds a new data item to the tail of the data image linked list.
 * 
 * @param head Double pointer to the head of the data image linked list.
 * @param address Memory offset address (DC value).
 * @param data Data payload to store.
 * @param byte_size Memory allocation size in bytes (1 for byte/string, 2 for half-word, 4 for word).
 * @return int 1 if added successfully, 0 on dynamic memory allocation failure.
 */
int add_to_data_image(DataNode **head, int address, unsigned long data, int byte_size);

/**
 * @brief Deallocates all dynamically allocated memory for the data image linked list.
 * 
 * @param head Pointer to the head node of the data image list.
 */
void free_data_image(DataNode *head);

/**
 * @brief Writes formatted byte output to an object (.ob) file handle.
 * 
 * @param out Handle to the output file stream.
 * @param address Base memory address for the line.
 * @param bytes Pointer to array of byte values to write.
 * @param count Number of bytes in the array.
 */
void print_object_line(FILE *out, int address, const unsigned char *bytes, int count);

/**
 * @brief Retrieves the current Data Counter (DC) value.
 * 
 * @return int Current DC value.
 */
int get_dc(void);

/**
 * @brief Adjusts data item addresses by shifting them relative to the final Instruction Counter (ICF).
 * 
 * Executed after Pass 1 to place the data segment immediately following the code segment in memory.
 * 
 * @param head Pointer to the head of the data image list.
 * @param icf Final Instruction Counter value from Pass 1.
 */
void relocate_data_image(DataNode *head, int icf);
#endif /* DATA_IMAGE_H */

