# Zara Programming Language Compiler

## Project Overview

Zara is a programming language for which our group is designing and implementing a compiler as part of the Compiler Construction course.

The compiler will support data types, operators, control structures, subprograms, and object-oriented features as specified in the project assignment.

## Project Information

Course:CCS 3207 Compiler Construction
Project:Zara Programming Language Compiler
Academic Year:2026
Group:Group20
Group Members:5

## Group Members and Responsibilities

| Name | Registration Number | Responsibility |
| Buno Hussein | C026-01-0767/2024 | Symbol Table,Lexical Analysis |
| Micah Kiprotich |  C026-01-2795/2021 | Syntax Analysis,Semantic Analysis  |
| Morris Karani | C026-01-0768/2024 | Syntax-Directed Translation,Intermediate Code Generation  |
| Hannah Ng’endo | C026-01-2421/2024 | Code Optimization,Object-Oriented Features  |
| Precious Nkatha | C026-01-2714/2024 | Machine Code Generation,Error Handling and Recovery  |

## Compiler Features

- Symbol Table
- Lexical Analysis
- Syntax Analysis
- Semantic Analysis
- Syntax-Directed Translation
- Intermediate Code Generation
- Code Optimization
- Object-Oriented Features
- Machine Code Generation
- Error Handling and Recovery

## Repository Structure

```text
Zara-Compiler-2026-Group10/
├── README.md
├── .gitignore
├── docs/
├── src/
├── tests/
└── examples/
```

## Development and Collaboration

This project is managed using GitHub.

Group members will contribute through branches, commits, and pull requests.

Weekly progress updates will be documented in the repository.

## Project Status

Currently setting up the project repository.

## Week 1: Symbol Table Implementation

### Overview

The Zara Compiler Symbol Table is implemented in C. It manages information about identifiers declared in a Zara program and provides the foundation for semantic analysis.

The implementation uses a hash table for efficient symbol lookup within individual lexical scopes. Scopes are organized into a tree to support nested blocks, functions, and variable shadowing.

### Features

The current implementation supports:

- **Data types:** Void, Integer, Float, String, Array, and Stack.
- **Symbol categories:** Variables, constants, parameters, and functions.
- **Symbol declaration:** Registering identifiers and detecting duplicate declarations within the same scope.
- **Symbol lookup:** Searching for identifiers in the current scope and enclosing scopes.
- **Scope management:** Global, function, and nested block scopes.
- **Variable shadowing:** Allowing an inner scope to declare an identifier with the same name as one in an outer scope.
- **Function information:** Recording return types, parameter names, and parameter types.
- **Semantic checks:** Checking assignment type compatibility, mutability, and function-call arguments.
- **Initialization tracking:** Recording whether a variable has been initialized.
- **Source tracking:** Recording declaration line and column numbers.
- **Memory management:** Allocating and releasing symbol-table resources.

### Project Structure

```text
src/
└── symbol_table/
    ├── symbol_table.h
    └── symbol_table.c

examples/
└── symbol_table_demo.c
```

### Technologies

- Programming Language: C
- Compiler: GCC
- C Standard: C11
- Development Environment: Visual Studio Code

### Compilation and Execution

Run the following commands from the repository root directory using Windows PowerShell.

Compile:

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Isrc/symbol_table src/symbol_table/symbol_table.c examples/symbol_table_demo.c -o examples/symbol_table_demo.exe
```

Execute:

```powershell
.\examples\symbol_table_demo.exe
```

### Demonstration and Testing

The demonstration program tests:

1. Symbol table initialization.
2. Declaration of variables, constants, arrays, and stacks.
3. Function declaration and parameter registration.
4. Creation of nested scopes.
5. Identifier lookup and variable shadowing.
6. Assignment type and mutability validation.
7. Function-call argument validation.
8. Duplicate declaration detection.
9. Symbol-table display and memory cleanup.

### Implementation Note

The symbol table stores compile-time information about identifiers. It does not execute Zara programs or manage their runtime variable values.

Arrays and stacks are represented by their type information, including element types and array lengths where applicable. Their actual runtime elements and operations belong to later implementation stages.
