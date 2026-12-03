# 🖥️ Assembler Project - 20465 System Software Lab

This project presents a complete implementation in **C** of an **Assembler** that translates programs written in symbolic assembly language into binary machine code for a hypothetical 32-bit CPU.  
The project was created as part of the final project (MAMAN 14) in the System Software Lab course (20465) at The Open University of Israel.

---

## 📌 Project Overview & Objectives

The assembler receives source files written in assembly language (with a `.as` extension), processes them through a multi-pass compilation pipeline, and generates binary output files and linking files provided no syntax or semantic errors are found in the code.

### Key Architecture Details (Hypothetical Machine):
* **Registers:** 32 general-purpose registers (`$0` to `$31`), each 32 bits wide.
* **Memory:** $2^{25}$ bytes (Byte-addressable), formatted in **Little-Endian**.
* **Data Representation:** Support for integers (positive and negative using 2's complement) and ASCII characters.
* **Instruction Format:** 32 bits per instruction, divided into 3 instruction types (R, I, J).

---

## 🔄 Assembler Pipeline & Phases

Translation takes place in three main stages:

1. **Pre-Assembler Stage (Macro Expansion):**
   * Scans the source file (`.as`) and identifies macro definitions (`mcro` ... `mcroend`).
   * Expands macro calls inline and generates an expanded source file (`.am`).

2. **First Pass:**
   * Parses lines of code, performs syntax analysis, and identifies labels.
   * Constructs the **Symbol Table** and classifies symbols (Code, Data, Entry, External).
   * Builds the instruction image (IC starting at address 100) and data image (DC).
   * Updates data addresses after reading all instructions.

3. **Second Pass:**
   * Completes encoding of branching and jump instructions (Branching & Jump Offsets) by fetching addresses from the symbol table.
   * Processes `.entry` directives and `.extern` external references.
   * Generates final binary object and linking files if no errors were detected.

---

## ⚙️ Instruction Set & Directives Specification

The project supports 27 MIPS-based instructions:
* **R-Type Instructions:** `add`, `sub`, `and`, `or`, `nor`, `move`, `mvhi`, `mvlo`.
* **I-Type Instructions:** `addi`, `subi`, `andi`, `ori`, `nori`, `bne`, `beq`, `blt`, `bgt`, `lb`, `sb`, `lw`, `sw`, `lh`, `sh`.
* **J-Type Instructions:** `jmp`, `la`, `call`, `hlt`.

### Memory & Linking Directives:
* `.db` / `.dh` / `.dw`: Allocates data of size byte (8 bits), half-word (16 bits), and word (32 bits).
* `.asciz`: Stores a null-terminated string (`\0`).
* `.entry` / `.extern`: Defines symbols as entry points or external references from other files.

---

## 📂 Input & Output Files

For each input file `filename.as` passed to the assembler, the following files are produced:
* **`filename.am`**: The source code file after macro expansion.
* **`filename.ob`**: Machine code and encoded data image (Object File) in hexadecimal and decimal format.
* **`filename.ent`**: Details entry labels (`.entry`) and their memory addresses (created only if entry directives exist).
* **`filename.ext`**: Details external symbol references (`.extern`) and the memory address where the reference occurred (created only if external references exist).

---

## 🛠️ Compilation & Execution

The project is built according to the **ANSI C (C90)** standard with all GCC warning flags enabled:

```bash
# Compilation using Makefile
make

# Running the assembler for one or more files (omit the .as extension in the argument)
./assembler file1 file2
