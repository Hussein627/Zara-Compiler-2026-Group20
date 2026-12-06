# Zara Symbol Table — Design and Implementation

## 1. Purpose

The symbol table stores information about identifiers declared in a Zara program. An identifier may represent a variable, constant, function parameter, or function. The compiler can consult this information while checking declarations and analysing program semantics.

For example, after processing a declaration such as:

```zara
Integer age = 23;
```

the symbol table records information about `age`, including its name, symbol category, data type, scope, mutability, initialization state, and declaration position in the source file.

This module is a compiler data structure. It is **not** a runtime memory store: it does not execute Zara statements or hold the changing values of ordinary variables.

## 2. Design goals

The implementation is designed to:

- insert and retrieve identifiers efficiently;
- detect duplicate declarations in the same scope;
- support nested scopes and identifier shadowing;
- represent Zara's primitive and collection types;
- store function return types and parameter signatures;
- support semantic checks for assignments and function calls;
- retain declaration line and column information for diagnostics; and
- release dynamically allocated memory safely when the table is destroyed.

## 3. Main data structures

The implementation uses four central structures: `SymbolTable`, `Scope`, `Symbol`, and `Type`.

### 3.1 `SymbolTable`

`SymbolTable` is the manager for the complete table. It keeps track of:

| Field             | Purpose                                                     |
| ----------------- | ----------------------------------------------------------- |
| `global_scope`  | Points to the global scope created during initialization.   |
| `current_scope` | Points to the scope in which new declarations are inserted. |
| `bucket_count`  | Number of hash buckets allocated for each scope.            |
| `next_scope_id` | Supplies an identifier to each newly created scope.         |
| `initialized`   | Indicates whether initialization succeeded.                 |

The global scope is created by `symbol_table_init`. The default bucket count is `SYMBOL_TABLE_DEFAULT_BUCKET_COUNT` (127), although a caller may request another count.

### 3.2 `Scope`

Each scope has its own hash table. A scope also stores its name, kind, unique ID, nesting depth, parent pointer, and links to its child scopes.

The scope kinds are:

- `SCOPE_GLOBAL` — the outermost scope;
- `SCOPE_FUNCTION` — a function's local scope; and
- `SCOPE_BLOCK` — a nested block scope, such as an `if` block.

Scopes are connected as a tree. The `parent` pointer allows lookup to move outwards, while the child and sibling pointers preserve the scope hierarchy. Leaving a scope changes the current-scope pointer to the parent; it does not immediately destroy the scope. The complete tree is released by `symbol_table_destroy`.

Conceptual example:

```text
Global scope
│
├── Function scope: calculatePay
│   │
│   └── Block scope: if_block
│
└── Function scope: displayStudent
```

### 3.3 `Symbol`

A symbol is one entry in a scope's hash table. It stores:

| Information          | Description                                                    |
| -------------------- | -------------------------------------------------------------- |
| Identifier name      | The declared name, such as `age` or `calculatePay`.        |
| Symbol kind          | Variable, constant, parameter, or function.                    |
| Type                 | The declared type, or the return type for a function.          |
| Mutability           | Whether the identifier may be assigned to.                     |
| Initialization state | Whether semantic analysis currently considers it initialized.  |
| Constant value       | An optional compile-time value for supported scalar constants. |
| Source position      | The declaration's line and column.                             |
| Declaring scope      | The scope in which the identifier was declared.                |
| Function parameters  | Parameter names and types for function symbols.                |

The symbol kinds are represented by `SYMBOL_VARIABLE`, `SYMBOL_CONSTANT`, `SYMBOL_PARAMETER`, and `SYMBOL_FUNCTION`.

### 3.4 `Type`

The `Type` structure represents a Zara data type. The supported type kinds are:

- `Void`
- `Integer`
- `Float`
- `String`
- `Array<T, length>` or a dynamic `Array<T>`
- `Stack<T>`

An array or stack owns a nested `Type` describing its element type. A fixed-size array also records its length. For example, `Array<Integer, 5>` represents an array of five integers, while `Stack<String>` represents a stack whose elements are strings.

The type helpers construct, clone, compare, print, and destroy type descriptions. `type_equals` compares the complete type description, including collection element types and fixed array lengths.

## 4. Hash-table design

Each scope stores its own identifiers in a hash table implemented as an array of bucket pointers.

### 4.1 Hashing

The function `hash_name` applies the 64-bit FNV-1a hash to an identifier name and reduces the result to a valid bucket index:

```text
bucket index = hash(identifier name) modulo bucket count
```

This maps an identifier to the bucket in which the symbol should be stored or searched for.

### 4.2 Collision handling

Different identifiers can produce the same bucket index. This is called a **hash collision**. The implementation handles collisions through **separate chaining**: each bucket points to a linked list of symbols. A symbol contains `next_in_bucket`, which links it to the next symbol in that chain.

When searching a bucket, the implementation compares the requested name with each stored name using `strcmp` until it finds a match or reaches the end of the chain.

### 4.3 Expected performance

With a reasonably distributed hash function and a suitable number of buckets, insertion and lookup in one scope are expected to take approximately constant time, O(1), on average. If many identifiers collide into one bucket, an operation can take O(n) time for that scope. A normal lexical lookup may search several scopes, so its cost also depends on the number of enclosing scopes.

The implementation does not currently resize or rehash a scope's bucket array automatically.

## 5. Scope and name-resolution rules

The implementation follows lexical (nested) scope rules.

### Declaration

A new symbol is inserted into the **current scope only**. Before insertion, the implementation checks whether the same name already exists in that current scope. If it does, the declaration is rejected with `ST_DUPLICATE_SYMBOL`.

A declaration in an inner scope may use a name that already exists in an outer scope. This is called **shadowing**.

### Lookup

`symbol_lookup` begins in the current scope. If the name is not found, it checks the parent scope, then the next parent, continuing until the global scope is reached or the name is found.

`symbol_lookup_current_scope` checks only the current scope. `symbol_lookup_in_scope` searches a specified scope.

Example:

```text
Global scope:       age -> Integer
    │
    └── if_block:   age -> Float
```

Inside `if_block`, looking up `age` returns the inner `Float` symbol first. After leaving `if_block`, looking up `age` returns the global `Integer` symbol.

## 6. Declaration and semantic-analysis operations

The public interface in `symbol_table.h` provides the following main operations:

| Operation            | Main function(s)                                   | Responsibility                                                       |
| -------------------- | -------------------------------------------------- | -------------------------------------------------------------------- |
| Initialize / destroy | `symbol_table_init`, `symbol_table_destroy`    | Create the global scope and release all table memory.                |
| Enter / leave scope  | `symbol_scope_enter`, `symbol_scope_leave`     | Move into a nested scope or return to its parent.                    |
| Declare variable     | `symbol_declare_variable`                        | Add a variable with a type, mutability, and initialisation state.    |
| Declare constant     | `symbol_declare_constant`                        | Add an immutable constant with a supported scalar value.             |
| Declare parameter    | `symbol_declare_parameter`                       | Add a function parameter to the current function scope.              |
| Declare function     | `symbol_declare_function`                        | Add a function's return type and parameter signature.                |
| Search               | `symbol_lookup`, `symbol_lookup_current_scope` | Retrieve a symbol by name.                                           |
| Check assignment     | `symbol_check_assignment`                        | Check that the target exists, is mutable, and has a compatible type. |
| Check function call  | `symbol_check_function_call`                     | Check the callee, argument count, and argument types.                |
| Print report         | `symbol_print`, `symbol_table_print`           | Display symbol information and the scope tree.                       |

### Assignment checking

`symbol_check_assignment` performs semantic checks. It rejects an assignment when the identifier cannot be found, when the target is a function, when the target is immutable, or when the assigned type does not exactly match the declared type. A successful check marks the symbol as initialized.

This function validates an assignment; it does not perform a runtime write to a variable's storage location.

### Function-call checking

A function symbol stores its return type and an ordered list of parameter names and types. `symbol_check_function_call` verifies that the name resolves to a function, that the number of arguments is correct, and that each argument type matches the corresponding parameter type.

The current implementation uses exact type equality. It does not perform implicit numeric conversions such as converting an `Integer` argument to `Float`.

## 7. Typical compiler workflow

A parser or semantic-analysis phase can use the module in this order:

1. Initialize the symbol table. The global scope is created automatically.
2. When a declaration is recognized, construct its `Type` and call the appropriate declaration function.
3. Before entering a function body, enter its function scope and declare its parameters there.
4. When entering a nested block, call `symbol_scope_enter` with `SCOPE_BLOCK`.
5. When an identifier is used, call `symbol_lookup` to resolve it.
6. For assignments and function calls, invoke the corresponding semantic-checking function.
7. When leaving a block or function, call `symbol_scope_leave`.
8. At the end of the compiler operation, call `symbol_table_destroy` and destroy any caller-owned temporary types or constant values.

The supplied demonstration program exercises declarations, collection types, function signatures, nested scopes, shadowing, lookup, assignment checks, function-call checks, duplicate detection, and table printing.

## 8. Memory ownership

The implementation dynamically allocates scopes, symbols, identifier names, function parameter information, and nested collection-type descriptions. It copies the type and constant information supplied during declarations, so symbols own their stored copies rather than relying on temporary caller variables remaining alive.

`symbol_table_destroy` recursively destroys the scope tree and all symbols within it. Callers should also destroy temporary `Type` and `ConstantValue` objects that they construct for their own use, using `type_destroy` and `constant_value_destroy` as appropriate.

## 9. Current scope and limitations

This is a symbol-table and semantic-checking component, not a complete Zara compiler. In particular:

- it does not tokenize or parse Zara source code;
- it does not execute statements or manage runtime variable values;
- arrays and stacks are represented by type metadata only; their elements and operations are not implemented here;
- constant values are currently supported for `Integer`, `Float`, and `String` scalar types;
- assignment and function-call checks use exact type matching, with no implicit conversions; and
- it does not yet connect directly to the lexer, parser, or a complete semantic-analysis pipeline.

These responsibilities can be integrated in later compiler stages without changing the basic purpose of the symbol table.

## 10. Summary

The Zara symbol table combines a hash table for efficient identifier access with a scope tree for lexical name resolution. Each symbol records the declaration information needed by later compiler phases. This design supports duplicate detection, nested scopes, shadowing, type-aware semantic checks, and useful compiler diagnostics while keeping runtime execution outside the module's responsibility.
