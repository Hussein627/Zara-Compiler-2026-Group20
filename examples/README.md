
# Zara Compiler Examples

This directory contains demonstration programs used to test and demonstrate the functionality of the Zara Compiler components.

## Available Examples

### 1. Symbol Table Demonstration

**Source file:** `symbol_table_demo.c`

**Purpose:**

Demonstrates the functionality of the Zara Compiler Symbol Table module, including:

- Symbol table initialization.
- Variable and constant declarations.
- Integer, Float, String, Array and Stack data types.
- Function declarations and parameters.
- Global, function and nested block scopes.
- Identifier lookup and retrieval.
- Variable shadowing.
- Assignment and semantic validation.
- Duplicate declaration detection.
- Displaying symbol information.

**Dependencies:**

The demonstration uses the symbol table implementation located in:

```text
src/symbol_table/
    symbol_table.h
    symbol_table.c
```

## Compilation and Execution

Run the following commands from the root directory of the repository.

**Compile:**

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Isrc/symbol_table src/symbol_table/symbol_table.c examples/symbol_table_demo.c -o examples/symbol_table_demo.exe
```

**Execute:**

```powershell
.\examples\symbol_table_demo.exe
```

## Expected Results

The demonstration should display the symbol table organized by lexical scope, including the symbols declared in each scope and their associated information.

It also exercises the symbol table's declaration, lookup and semantic validation operations.

## Adding New Examples

Future compiler components may have their own demonstration programs in this directory.

Each new example should include its source filename, purpose, dependencies, compilation command and execution instructions.
