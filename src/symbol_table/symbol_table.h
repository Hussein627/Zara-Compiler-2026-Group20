#ifndef ZARA_SYMBOL_TABLE_H
#define ZARA_SYMBOL_TABLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SYMBOL_TABLE_DEFAULT_BUCKET_COUNT 127u
#define SYMBOL_TABLE_ERROR_CAPACITY 256u

typedef enum {
    TYPE_VOID,
    TYPE_INTEGER,
    TYPE_FLOAT,
    TYPE_STRING,
    TYPE_ARRAY,
    TYPE_STACK
} TypeKind;

typedef struct Type {
    TypeKind kind;
    struct Type *element_type; /* Owned by this Type for Array and Stack. */
    size_t array_length;
    bool has_array_length;
} Type;

typedef struct ConstantValue {
    TypeKind kind;
    union {
        int integer_value;
        double float_value;
        char *string_value; /* Owned by the ConstantValue after cloning. */
    } as;
} ConstantValue;

typedef enum {
    SYMBOL_VARIABLE,
    SYMBOL_CONSTANT,
    SYMBOL_PARAMETER,
    SYMBOL_FUNCTION
} SymbolKind;

typedef enum {
    SCOPE_GLOBAL,
    SCOPE_FUNCTION,
    SCOPE_BLOCK
} ScopeKind;

typedef enum {
    ST_OK = 0,
    ST_INVALID_ARGUMENT,
    ST_OUT_OF_MEMORY,
    ST_DUPLICATE_SYMBOL,
    ST_NOT_FOUND,
    ST_WRONG_SYMBOL_KIND,
    ST_TYPE_MISMATCH,
    ST_INVALID_OPERATION
} SymbolTableStatus;

typedef struct Symbol Symbol;
typedef struct Scope Scope;

typedef struct SymbolTable {
    Scope *global_scope;
    Scope *current_scope;
    size_t bucket_count;
    size_t next_scope_id;
    bool initialized;
} SymbolTable;

typedef struct ParameterSpec {
    const char *name;
    const Type *type;
} ParameterSpec;

/* Type construction, copying, comparison and display. */
Type type_make(TypeKind kind);
bool type_make_array(Type *out, const Type *element_type,
                     bool has_length, size_t length);
bool type_make_stack(Type *out, const Type *element_type);
bool type_clone(Type *out, const Type *source);
void type_destroy(Type *type);
bool type_equals(const Type *left, const Type *right);
const char *type_kind_name(TypeKind kind);
void type_print(FILE *stream, const Type *type);

/* Constant constructors and cleanup. String values are copied. */
ConstantValue constant_integer(int value);
ConstantValue constant_float(double value);
bool constant_string(ConstantValue *out, const char *value);
bool constant_value_clone(ConstantValue *out, const ConstantValue *source);
void constant_value_destroy(ConstantValue *value);
void constant_value_print(FILE *stream, const ConstantValue *value);

/* Symbol-table lifecycle and lexical scope management. */
SymbolTableStatus symbol_table_init(SymbolTable *table,
                                   size_t bucket_count,
                                   char *error, size_t error_capacity);
void symbol_table_destroy(SymbolTable *table);
SymbolTableStatus symbol_scope_enter(SymbolTable *table,
                                     const char *scope_name,
                                     ScopeKind kind,
                                     char *error, size_t error_capacity);
SymbolTableStatus symbol_scope_leave(SymbolTable *table,
                                     char *error, size_t error_capacity);
const char *symbol_scope_name(const SymbolTable *table);
size_t symbol_scope_depth(const SymbolTable *table);

/* Declarations. A declaration only enters the current scope. */
SymbolTableStatus symbol_declare_variable(SymbolTable *table,
                                          const char *name,
                                          const Type *type,
                                          bool is_mutable,
                                          bool is_initialized,
                                          size_t line, size_t column,
                                          Symbol **out_symbol,
                                          char *error, size_t error_capacity);
SymbolTableStatus symbol_declare_constant(SymbolTable *table,
                                          const char *name,
                                          const Type *type,
                                          const ConstantValue *value,
                                          size_t line, size_t column,
                                          Symbol **out_symbol,
                                          char *error, size_t error_capacity);
SymbolTableStatus symbol_declare_parameter(SymbolTable *table,
                                            const char *name,
                                            const Type *type,
                                            size_t line, size_t column,
                                            Symbol **out_symbol,
                                            char *error, size_t error_capacity);
SymbolTableStatus symbol_declare_function(SymbolTable *table,
                                          const char *name,
                                          const Type *return_type,
                                          const ParameterSpec *parameters,
                                          size_t parameter_count,
                                          size_t line, size_t column,
                                          Symbol **out_symbol,
                                          char *error, size_t error_capacity);

/* Lookup: normal lookup walks from current scope towards global scope. */
Symbol *symbol_lookup(SymbolTable *table, const char *name);
Symbol *symbol_lookup_current_scope(SymbolTable *table, const char *name);
Symbol *symbol_lookup_in_scope(const Scope *scope, const char *name);

/* Semantic-analysis metadata updates; this is not runtime assignment. */
SymbolTableStatus symbol_mark_initialized(SymbolTable *table,
                                          const char *name,
                                          bool initialized,
                                          char *error, size_t error_capacity);
SymbolTableStatus symbol_check_assignment(SymbolTable *table,
                                           const char *name,
                                           const Type *assigned_type,
                                           size_t line, size_t column,
                                           char *error, size_t error_capacity);
SymbolTableStatus symbol_check_function_call(SymbolTable *table,
                                              const char *function_name,
                                              const Type *argument_types,
                                              size_t argument_count,
                                              Symbol **out_function,
                                              char *error, size_t error_capacity);

/* Read-only symbol accessors. */
const char *symbol_name(const Symbol *symbol);
SymbolKind symbol_kind(const Symbol *symbol);
const Type *symbol_type(const Symbol *symbol);
const char *symbol_declaring_scope(const Symbol *symbol);
bool symbol_is_mutable(const Symbol *symbol);
bool symbol_is_initialized(const Symbol *symbol);
bool symbol_has_constant_value(const Symbol *symbol);
const ConstantValue *symbol_constant_value(const Symbol *symbol);
size_t symbol_line(const Symbol *symbol);
size_t symbol_column(const Symbol *symbol);
size_t symbol_parameter_count(const Symbol *symbol);
const char *symbol_parameter_name(const Symbol *symbol, size_t index);
const Type *symbol_parameter_type(const Symbol *symbol, size_t index);
const char *symbol_kind_name(SymbolKind kind);

/* Human-readable reports useful for tests and compiler diagnostics. */
void symbol_print(FILE *stream, const Symbol *symbol);
void symbol_table_print(FILE *stream, const SymbolTable *table);
const char *symbol_table_status_name(SymbolTableStatus status);

#ifdef __cplusplus
}
#endif

#endif
