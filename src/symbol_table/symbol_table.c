#include "symbol_table.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct Parameter {
    char *name;
    Type type;
};

typedef struct Parameter Parameter;

struct Symbol {
    char *name;
    SymbolKind kind;
    Type type;                 /* Variable/constant/parameter type, or function return type. */
    bool is_mutable;
    bool is_initialized;
    bool has_constant_value;
    ConstantValue constant_value;
    size_t line;
    size_t column;
    Scope *declaring_scope;
    Parameter *parameters;     /* Used only for functions. */
    size_t parameter_count;
    Symbol *next_in_bucket;
};

struct Scope {
    char *name;
    ScopeKind kind;
    size_t id;
    size_t depth;
    Scope *parent;
    Scope *first_child;
    Scope *next_sibling;
    Symbol **buckets;
    size_t bucket_count;
};

static void set_error(char *buffer, size_t capacity, const char *message) {
    if (buffer != NULL && capacity > 0) {
        (void)snprintf(buffer, capacity, "%s", message != NULL ? message : "");
    }
}

static char *copy_string(const char *source) {
    size_t length;
    char *copy;

    if (source == NULL) {
        return NULL;
    }
    length = strlen(source) + 1u;
    copy = (char *)malloc(length);
    if (copy != NULL) {
        memcpy(copy, source, length);
    }
    return copy;
}

static bool valid_identifier_text(const char *name) {
    return name != NULL && name[0] != '\0';
}

static bool type_is_valid(const Type *type) {
    if (type == NULL) {
        return false;
    }
    switch (type->kind) {
        case TYPE_VOID:
        case TYPE_INTEGER:
        case TYPE_FLOAT:
        case TYPE_STRING:
            return type->element_type == NULL && !type->has_array_length;
        case TYPE_ARRAY:
            return type->element_type != NULL &&
                   type->element_type->kind != TYPE_VOID &&
                   type_is_valid(type->element_type);
        case TYPE_STACK:
            return type->element_type != NULL &&
                   type->element_type->kind != TYPE_VOID &&
                   type_is_valid(type->element_type) &&
                   !type->has_array_length;
        default:
            return false;
    }
}

Type type_make(TypeKind kind) {
    Type result;
    result.kind = kind;
    result.element_type = NULL;
    result.array_length = 0u;
    result.has_array_length = false;
    return result;
}

bool type_clone(Type *out, const Type *source) {
    if (out == NULL || !type_is_valid(source)) {
        return false;
    }

    *out = type_make(source->kind);
    out->array_length = source->array_length;
    out->has_array_length = source->has_array_length;

    if (source->element_type != NULL) {
        out->element_type = (Type *)malloc(sizeof(Type));
        if (out->element_type == NULL) {
            *out = type_make(TYPE_VOID);
            return false;
        }
        if (!type_clone(out->element_type, source->element_type)) {
            free(out->element_type);
            out->element_type = NULL;
            *out = type_make(TYPE_VOID);
            return false;
        }
    }
    return true;
}

bool type_make_array(Type *out, const Type *element_type,
                     bool has_length, size_t length) {
    if (out == NULL || !type_is_valid(element_type) ||
        element_type->kind == TYPE_VOID) {
        return false;
    }

    *out = type_make(TYPE_ARRAY);
    out->element_type = (Type *)malloc(sizeof(Type));
    if (out->element_type == NULL) {
        return false;
    }
    if (!type_clone(out->element_type, element_type)) {
        free(out->element_type);
        out->element_type = NULL;
        return false;
    }
    out->has_array_length = has_length;
    out->array_length = has_length ? length : 0u;
    return true;
}

bool type_make_stack(Type *out, const Type *element_type) {
    if (out == NULL || !type_is_valid(element_type) ||
        element_type->kind == TYPE_VOID) {
        return false;
    }

    *out = type_make(TYPE_STACK);
    out->element_type = (Type *)malloc(sizeof(Type));
    if (out->element_type == NULL) {
        return false;
    }
    if (!type_clone(out->element_type, element_type)) {
        free(out->element_type);
        out->element_type = NULL;
        return false;
    }
    return true;
}

void type_destroy(Type *type) {
    if (type == NULL) {
        return;
    }
    if (type->element_type != NULL) {
        type_destroy(type->element_type);
        free(type->element_type);
        type->element_type = NULL;
    }
    type->kind = TYPE_VOID;
    type->array_length = 0u;
    type->has_array_length = false;
}

bool type_equals(const Type *left, const Type *right) {
    if (!type_is_valid(left) || !type_is_valid(right) || left->kind != right->kind) {
        return false;
    }
    if (left->kind == TYPE_ARRAY || left->kind == TYPE_STACK) {
        if (!type_equals(left->element_type, right->element_type)) {
            return false;
        }
        if (left->kind == TYPE_ARRAY) {
            return left->has_array_length == right->has_array_length &&
                   (!left->has_array_length || left->array_length == right->array_length);
        }
    }
    return true;
}

const char *type_kind_name(TypeKind kind) {
    switch (kind) {
        case TYPE_VOID:    return "Void";
        case TYPE_INTEGER: return "Integer";
        case TYPE_FLOAT:   return "Float";
        case TYPE_STRING:  return "String";
        case TYPE_ARRAY:   return "Array";
        case TYPE_STACK:   return "Stack";
        default:           return "<invalid-type>";
    }
}

void type_print(FILE *stream, const Type *type) {
    if (stream == NULL) {
        return;
    }
    if (!type_is_valid(type)) {
        (void)fprintf(stream, "<invalid-type>");
        return;
    }
    if (type->kind == TYPE_ARRAY || type->kind == TYPE_STACK) {
        (void)fprintf(stream, "%s<", type_kind_name(type->kind));
        type_print(stream, type->element_type);
        if (type->kind == TYPE_ARRAY) {
            if (type->has_array_length) {
                (void)fprintf(stream, ", %zu", type->array_length);
            } else {
                (void)fprintf(stream, ", dynamic");
            }
        }
        (void)fprintf(stream, ">");
    } else {
        (void)fprintf(stream, "%s", type_kind_name(type->kind));
    }
}

ConstantValue constant_integer(int value) {
    ConstantValue result;
    result.kind = TYPE_INTEGER;
    result.as.integer_value = value;
    return result;
}

ConstantValue constant_float(double value) {
    ConstantValue result;
    result.kind = TYPE_FLOAT;
    result.as.float_value = value;
    return result;
}

bool constant_string(ConstantValue *out, const char *value) {
    if (out == NULL || value == NULL) {
        return false;
    }
    out->kind = TYPE_STRING;
    out->as.string_value = copy_string(value);
    return out->as.string_value != NULL;
}

bool constant_value_clone(ConstantValue *out, const ConstantValue *source) {
    if (out == NULL || source == NULL) {
        return false;
    }
    out->kind = source->kind;
    switch (source->kind) {
        case TYPE_INTEGER:
            out->as.integer_value = source->as.integer_value;
            return true;
        case TYPE_FLOAT:
            out->as.float_value = source->as.float_value;
            return true;
        case TYPE_STRING:
            out->as.string_value = copy_string(source->as.string_value);
            return out->as.string_value != NULL;
        default:
            return false;
    }
}

void constant_value_destroy(ConstantValue *value) {
    if (value == NULL) {
        return;
    }
    if (value->kind == TYPE_STRING) {
        free(value->as.string_value);
        value->as.string_value = NULL;
    }
    value->kind = TYPE_VOID;
}

void constant_value_print(FILE *stream, const ConstantValue *value) {
    if (stream == NULL || value == NULL) {
        return;
    }
    switch (value->kind) {
        case TYPE_INTEGER:
            (void)fprintf(stream, "%d", value->as.integer_value);
            break;
        case TYPE_FLOAT:
            (void)fprintf(stream, "%.6g", value->as.float_value);
            break;
        case TYPE_STRING:
            (void)fprintf(stream, "\"%s\"", value->as.string_value != NULL ? value->as.string_value : "");
            break;
        default:
            (void)fprintf(stream, "<no constant value>");
            break;
    }
}

static size_t hash_name(const char *text, size_t bucket_count) {
    /* 64-bit FNV-1a; size_t safely reduces it to the selected bucket range. */
    uint64_t hash = UINT64_C(14695981039346656037);
    const unsigned char *cursor = (const unsigned char *)text;
    while (*cursor != '\0') {
        hash ^= (uint64_t)*cursor++;
        hash *= UINT64_C(1099511628211);
    }
    return (size_t)(hash % (uint64_t)bucket_count);
}

static Scope *scope_create(const char *name, ScopeKind kind, Scope *parent,
                           size_t id, size_t bucket_count) {
    Scope *scope;
    scope = (Scope *)calloc(1u, sizeof(*scope));
    if (scope == NULL) {
        return NULL;
    }
    scope->name = copy_string(name);
    scope->buckets = (Symbol **)calloc(bucket_count, sizeof(Symbol *));
    if (scope->name == NULL || scope->buckets == NULL) {
        free(scope->name);
        free(scope->buckets);
        free(scope);
        return NULL;
    }
    scope->kind = kind;
    scope->parent = parent;
    scope->id = id;
    scope->depth = parent == NULL ? 0u : parent->depth + 1u;
    scope->bucket_count = bucket_count;
    return scope;
}

static void symbol_destroy(Symbol *symbol) {
    size_t i;
    if (symbol == NULL) {
        return;
    }
    free(symbol->name);
    type_destroy(&symbol->type);
    if (symbol->has_constant_value) {
        constant_value_destroy(&symbol->constant_value);
    }
    for (i = 0u; i < symbol->parameter_count; ++i) {
        free(symbol->parameters[i].name);
        type_destroy(&symbol->parameters[i].type);
    }
    free(symbol->parameters);
    free(symbol);
}

static void scope_destroy(Scope *scope) {
    size_t i;
    Scope *child;
    if (scope == NULL) {
        return;
    }
    child = scope->first_child;
    while (child != NULL) {
        Scope *next_child = child->next_sibling;
        scope_destroy(child);
        child = next_child;
    }
    for (i = 0u; i < scope->bucket_count; ++i) {
        Symbol *symbol = scope->buckets[i];
        while (symbol != NULL) {
            Symbol *next_symbol = symbol->next_in_bucket;
            symbol_destroy(symbol);
            symbol = next_symbol;
        }
    }
    free(scope->buckets);
    free(scope->name);
    free(scope);
}

SymbolTableStatus symbol_table_init(SymbolTable *table, size_t bucket_count,
                                    char *error, size_t error_capacity) {
    if (table == NULL) {
        set_error(error, error_capacity, "Symbol table pointer is null.");
        return ST_INVALID_ARGUMENT;
    }
    memset(table, 0, sizeof(*table));
    if (bucket_count == 0u) {
        bucket_count = SYMBOL_TABLE_DEFAULT_BUCKET_COUNT;
    }
    table->bucket_count = bucket_count;
    table->next_scope_id = 1u;
    table->global_scope = scope_create("global", SCOPE_GLOBAL, NULL, 0u, bucket_count);
    if (table->global_scope == NULL) {
        memset(table, 0, sizeof(*table));
        set_error(error, error_capacity, "Could not allocate the global scope.");
        return ST_OUT_OF_MEMORY;
    }
    table->current_scope = table->global_scope;
    table->initialized = true;
    set_error(error, error_capacity, "");
    return ST_OK;
}

void symbol_table_destroy(SymbolTable *table) {
    if (table == NULL) {
        return;
    }
    scope_destroy(table->global_scope);
    memset(table, 0, sizeof(*table));
}

SymbolTableStatus symbol_scope_enter(SymbolTable *table, const char *scope_name,
                                     ScopeKind kind, char *error, size_t error_capacity) {
    Scope *new_scope;
    Scope *last_child;
    if (table == NULL || !table->initialized || !valid_identifier_text(scope_name) ||
        kind == SCOPE_GLOBAL) {
        set_error(error, error_capacity, "Invalid scope entry request.");
        return ST_INVALID_ARGUMENT;
    }
    new_scope = scope_create(scope_name, kind, table->current_scope,
                             table->next_scope_id, table->bucket_count);
    if (new_scope == NULL) {
        set_error(error, error_capacity, "Could not allocate the new scope.");
        return ST_OUT_OF_MEMORY;
    }
    table->next_scope_id++;
    if (table->current_scope->first_child == NULL) {
        table->current_scope->first_child = new_scope;
    } else {
        last_child = table->current_scope->first_child;
        while (last_child->next_sibling != NULL) {
            last_child = last_child->next_sibling;
        }
        last_child->next_sibling = new_scope;
    }
    table->current_scope = new_scope;
    set_error(error, error_capacity, "");
    return ST_OK;
}

SymbolTableStatus symbol_scope_leave(SymbolTable *table,
                                     char *error, size_t error_capacity) {
    if (table == NULL || !table->initialized || table->current_scope == NULL) {
        set_error(error, error_capacity, "Symbol table is not initialized.");
        return ST_INVALID_ARGUMENT;
    }
    if (table->current_scope == table->global_scope) {
        set_error(error, error_capacity, "Cannot leave the global scope.");
        return ST_INVALID_OPERATION;
    }
    table->current_scope = table->current_scope->parent;
    set_error(error, error_capacity, "");
    return ST_OK;
}

const char *symbol_scope_name(const SymbolTable *table) {
    if (table == NULL || !table->initialized || table->current_scope == NULL) {
        return NULL;
    }
    return table->current_scope->name;
}

size_t symbol_scope_depth(const SymbolTable *table) {
    if (table == NULL || !table->initialized || table->current_scope == NULL) {
        return 0u;
    }
    return table->current_scope->depth;
}

Symbol *symbol_lookup_in_scope(const Scope *scope, const char *name) {
    size_t index;
    Symbol *symbol;
    if (scope == NULL || !valid_identifier_text(name)) {
        return NULL;
    }
    index = hash_name(name, scope->bucket_count);
    symbol = scope->buckets[index];
    while (symbol != NULL) {
        if (strcmp(symbol->name, name) == 0) {
            return symbol;
        }
        symbol = symbol->next_in_bucket;
    }
    return NULL;
}

Symbol *symbol_lookup_current_scope(SymbolTable *table, const char *name) {
    if (table == NULL || !table->initialized) {
        return NULL;
    }
    return symbol_lookup_in_scope(table->current_scope, name);
}

Symbol *symbol_lookup(SymbolTable *table, const char *name) {
    Scope *scope;
    if (table == NULL || !table->initialized || !valid_identifier_text(name)) {
        return NULL;
    }
    scope = table->current_scope;
    while (scope != NULL) {
        Symbol *found = symbol_lookup_in_scope(scope, name);
        if (found != NULL) {
            return found;
        }
        scope = scope->parent;
    }
    return NULL;
}

static SymbolTableStatus insert_symbol(SymbolTable *table, const char *name,
                                       SymbolKind kind, const Type *type,
                                       bool is_mutable, bool is_initialized,
                                       size_t line, size_t column,
                                       Symbol **out_symbol,
                                       char *error, size_t error_capacity) {
    Symbol *symbol;
    size_t index;
    if (out_symbol != NULL) {
        *out_symbol = NULL;
    }
    if (table == NULL || !table->initialized ||
        !valid_identifier_text(name) || !type_is_valid(type) ||
        strlen(name) > 255u) {
        set_error(error, error_capacity, "Invalid symbol declaration or type.");
        return ST_INVALID_ARGUMENT;
    }
    if (symbol_lookup_current_scope(table, name) != NULL) {
        if (error != NULL && error_capacity > 0u) {
            (void)snprintf(error, error_capacity,
                           "Identifier '%s' is already declared in scope '%s'.",
                           name, table->current_scope->name);
        }
        return ST_DUPLICATE_SYMBOL;
    }
    symbol = (Symbol *)calloc(1u, sizeof(*symbol));
    if (symbol == NULL) {
        set_error(error, error_capacity, "Could not allocate symbol entry.");
        return ST_OUT_OF_MEMORY;
    }
    symbol->name = copy_string(name);
    if (symbol->name == NULL || !type_clone(&symbol->type, type)) {
        free(symbol->name);
        free(symbol);
        set_error(error, error_capacity, "Could not copy symbol name or type.");
        return ST_OUT_OF_MEMORY;
    }
    symbol->kind = kind;
    symbol->is_mutable = is_mutable;
    symbol->is_initialized = is_initialized;
    symbol->line = line;
    symbol->column = column;
    symbol->declaring_scope = table->current_scope;

    index = hash_name(name, table->current_scope->bucket_count);
    symbol->next_in_bucket = table->current_scope->buckets[index];
    table->current_scope->buckets[index] = symbol;

    if (out_symbol != NULL) {
        *out_symbol = symbol;
    }
    set_error(error, error_capacity, "");
    return ST_OK;
}

SymbolTableStatus symbol_declare_variable(SymbolTable *table, const char *name,
                                          const Type *type, bool is_mutable,
                                          bool is_initialized, size_t line,
                                          size_t column, Symbol **out_symbol,
                                          char *error, size_t error_capacity) {
    if (type != NULL && type->kind == TYPE_VOID) {
        set_error(error, error_capacity, "A variable cannot have type Void.");
        return ST_TYPE_MISMATCH;
    }
    return insert_symbol(table, name, SYMBOL_VARIABLE, type, is_mutable,
                         is_initialized, line, column, out_symbol,
                         error, error_capacity);
}

SymbolTableStatus symbol_declare_constant(SymbolTable *table, const char *name,
                                          const Type *type,
                                          const ConstantValue *value,
                                          size_t line, size_t column,
                                          Symbol **out_symbol,
                                          char *error, size_t error_capacity) {
    SymbolTableStatus status;
    Symbol *symbol = NULL;
    if (type == NULL || value == NULL || type->kind != value->kind ||
        (value->kind != TYPE_INTEGER && value->kind != TYPE_FLOAT && value->kind != TYPE_STRING)) {
        set_error(error, error_capacity, "Constant value does not match a supported scalar type.");
        return ST_TYPE_MISMATCH;
    }
    status = insert_symbol(table, name, SYMBOL_CONSTANT, type, false, true,
                           line, column, &symbol, error, error_capacity);
    if (status != ST_OK) {
        return status;
    }
    if (!constant_value_clone(&symbol->constant_value, value)) {
        /* Remove the just-inserted entry if copying its value fails. */
        size_t index = hash_name(symbol->name, symbol->declaring_scope->bucket_count);
        Symbol **link = &symbol->declaring_scope->buckets[index];
        while (*link != NULL && *link != symbol) {
            link = &(*link)->next_in_bucket;
        }
        if (*link == symbol) {
            *link = symbol->next_in_bucket;
        }
        symbol_destroy(symbol);
        set_error(error, error_capacity, "Could not copy constant value.");
        return ST_OUT_OF_MEMORY;
    }
    symbol->has_constant_value = true;
    if (out_symbol != NULL) {
        *out_symbol = symbol;
    }
    return ST_OK;
}

SymbolTableStatus symbol_declare_parameter(SymbolTable *table, const char *name,
                                            const Type *type, size_t line,
                                            size_t column, Symbol **out_symbol,
                                            char *error, size_t error_capacity) {
    if (type != NULL && type->kind == TYPE_VOID) {
        set_error(error, error_capacity, "A parameter cannot have type Void.");
        return ST_TYPE_MISMATCH;
    }
    return insert_symbol(table, name, SYMBOL_PARAMETER, type, true, true,
                         line, column, out_symbol, error, error_capacity);
}

SymbolTableStatus symbol_declare_function(SymbolTable *table, const char *name,
                                          const Type *return_type,
                                          const ParameterSpec *parameters,
                                          size_t parameter_count,
                                          size_t line, size_t column,
                                          Symbol **out_symbol,
                                          char *error, size_t error_capacity) {
    SymbolTableStatus status;
    Symbol *function_symbol = NULL;
    size_t i;

    if (out_symbol != NULL) {
        *out_symbol = NULL;
    }
    if (return_type == NULL || !type_is_valid(return_type) ||
        (parameter_count > 0u && parameters == NULL)) {
        set_error(error, error_capacity, "Invalid function signature.");
        return ST_INVALID_ARGUMENT;
    }
    status = insert_symbol(table, name, SYMBOL_FUNCTION, return_type, false, true,
                           line, column, &function_symbol, error, error_capacity);
    if (status != ST_OK) {
        return status;
    }

    if (parameter_count > 0u) {
        function_symbol->parameters = (Parameter *)calloc(parameter_count, sizeof(Parameter));
        if (function_symbol->parameters == NULL) {
            /* Remove the partially constructed function symbol. */
            size_t index = hash_name(function_symbol->name, function_symbol->declaring_scope->bucket_count);
            Symbol **link = &function_symbol->declaring_scope->buckets[index];
            while (*link != NULL && *link != function_symbol) {
                link = &(*link)->next_in_bucket;
            }
            if (*link == function_symbol) {
                *link = function_symbol->next_in_bucket;
            }
            symbol_destroy(function_symbol);
            set_error(error, error_capacity, "Could not allocate function parameters.");
            return ST_OUT_OF_MEMORY;
        }
    }

    for (i = 0u; i < parameter_count; ++i) {
        size_t j;
        if (!valid_identifier_text(parameters[i].name) ||
            parameters[i].type == NULL || !type_is_valid(parameters[i].type) ||
            parameters[i].type->kind == TYPE_VOID) {
            set_error(error, error_capacity, "Function has an invalid parameter declaration.");
            goto rollback_function;
        }
        for (j = 0u; j < i; ++j) {
            if (strcmp(parameters[i].name, parameters[j].name) == 0) {
                set_error(error, error_capacity, "Function has duplicate parameter names.");
                goto rollback_function;
            }
        }
        function_symbol->parameters[i].name = copy_string(parameters[i].name);
        if (function_symbol->parameters[i].name == NULL ||
            !type_clone(&function_symbol->parameters[i].type, parameters[i].type)) {
            free(function_symbol->parameters[i].name);
            function_symbol->parameters[i].name = NULL;
            set_error(error, error_capacity, "Could not copy function parameter information.");
            goto rollback_function;
        }
        function_symbol->parameter_count++;
    }

    if (out_symbol != NULL) {
        *out_symbol = function_symbol;
    }
    set_error(error, error_capacity, "");
    return ST_OK;

rollback_function:
    {
        size_t index = hash_name(function_symbol->name, function_symbol->declaring_scope->bucket_count);
        Symbol **link = &function_symbol->declaring_scope->buckets[index];
        while (*link != NULL && *link != function_symbol) {
            link = &(*link)->next_in_bucket;
        }
        if (*link == function_symbol) {
            *link = function_symbol->next_in_bucket;
        }
        symbol_destroy(function_symbol);
    }
    return ST_INVALID_ARGUMENT;
}

SymbolTableStatus symbol_mark_initialized(SymbolTable *table, const char *name,
                                          bool initialized,
                                          char *error, size_t error_capacity) {
    Symbol *symbol = symbol_lookup(table, name);
    if (symbol == NULL) {
        if (error != NULL && error_capacity > 0u) {
            (void)snprintf(error, error_capacity, "Identifier '%s' was not found.",
                           name != NULL ? name : "<null>");
        }
        return ST_NOT_FOUND;
    }
    if (symbol->kind == SYMBOL_FUNCTION) {
        set_error(error, error_capacity, "Function initialization is not variable initialization.");
        return ST_WRONG_SYMBOL_KIND;
    }
    if (symbol->kind == SYMBOL_CONSTANT && !initialized) {
        set_error(error, error_capacity, "A declared constant cannot become uninitialized.");
        return ST_INVALID_OPERATION;
    }
    symbol->is_initialized = initialized;
    set_error(error, error_capacity, "");
    return ST_OK;
}

SymbolTableStatus symbol_check_assignment(SymbolTable *table, const char *name,
                                           const Type *assigned_type,
                                           size_t line, size_t column,
                                           char *error, size_t error_capacity) {
    Symbol *symbol = symbol_lookup(table, name);
    if (symbol == NULL) {
        if (error != NULL && error_capacity > 0u) {
            (void)snprintf(error, error_capacity,
                           "%zu:%zu: cannot assign to '%s': identifier not found.",
                           line, column, name != NULL ? name : "<null>");
        }
        return ST_NOT_FOUND;
    }
    if (symbol->kind == SYMBOL_FUNCTION) {
        set_error(error, error_capacity, "A function name cannot be used as an assignment target.");
        return ST_WRONG_SYMBOL_KIND;
    }
    if (!symbol->is_mutable || symbol->kind == SYMBOL_CONSTANT) {
        if (error != NULL && error_capacity > 0u) {
            (void)snprintf(error, error_capacity,
                           "%zu:%zu: cannot assign to '%s': it is immutable.",
                           line, column, symbol->name);
        }
        return ST_INVALID_OPERATION;
    }
    if (!type_is_valid(assigned_type) || !type_equals(&symbol->type, assigned_type)) {
        if (error != NULL && error_capacity > 0u) {
            (void)snprintf(error, error_capacity,
                           "%zu:%zu: type mismatch assigning to '%s'.",
                           line, column, symbol->name);
        }
        return ST_TYPE_MISMATCH;
    }

    symbol->is_initialized = true;
    set_error(error, error_capacity, "");
    return ST_OK;
}

SymbolTableStatus symbol_check_function_call(SymbolTable *table,
                                              const char *function_name,
                                              const Type *argument_types,
                                              size_t argument_count,
                                              Symbol **out_function,
                                              char *error, size_t error_capacity) {
    Symbol *function = symbol_lookup(table, function_name);
    size_t i;
    if (out_function != NULL) {
        *out_function = NULL;
    }
    if (function == NULL) {
        if (error != NULL && error_capacity > 0u) {
            (void)snprintf(error, error_capacity, "Function '%s' was not declared.",
                           function_name != NULL ? function_name : "<null>");
        }
        return ST_NOT_FOUND;
    }
    if (function->kind != SYMBOL_FUNCTION) {
        if (error != NULL && error_capacity > 0u) {
            (void)snprintf(error, error_capacity, "Identifier '%s' is not a function.", function->name);
        }
        return ST_WRONG_SYMBOL_KIND;
    }
    if (argument_count != function->parameter_count) {
        if (error != NULL && error_capacity > 0u) {
            (void)snprintf(error, error_capacity,
                           "Function '%s' expects %zu argument(s), but %zu were supplied.",
                           function->name, function->parameter_count, argument_count);
        }
        return ST_INVALID_ARGUMENT;
    }
    if (argument_count > 0u && argument_types == NULL) {
        set_error(error, error_capacity, "Argument type list is null.");
        return ST_INVALID_ARGUMENT;
    }
    for (i = 0u; i < argument_count; ++i) {
        if (!type_is_valid(&argument_types[i]) ||
            !type_equals(&function->parameters[i].type, &argument_types[i])) {
            if (error != NULL && error_capacity > 0u) {
                (void)snprintf(error, error_capacity,
                               "Argument %zu of '%s' has an incompatible type.",
                               i + 1u, function->name);
            }
            return ST_TYPE_MISMATCH;
        }
    }
    if (out_function != NULL) {
        *out_function = function;
    }
    set_error(error, error_capacity, "");
    return ST_OK;
}

const char *symbol_name(const Symbol *symbol) {
    return symbol != NULL ? symbol->name : NULL;
}

SymbolKind symbol_kind(const Symbol *symbol) {
    return symbol != NULL ? symbol->kind : SYMBOL_VARIABLE;
}

const Type *symbol_type(const Symbol *symbol) {
    return symbol != NULL ? &symbol->type : NULL;
}

const char *symbol_declaring_scope(const Symbol *symbol) {
    return symbol != NULL && symbol->declaring_scope != NULL ? symbol->declaring_scope->name : NULL;
}

bool symbol_is_mutable(const Symbol *symbol) {
    return symbol != NULL && symbol->is_mutable;
}

bool symbol_is_initialized(const Symbol *symbol) {
    return symbol != NULL && symbol->is_initialized;
}

bool symbol_has_constant_value(const Symbol *symbol) {
    return symbol != NULL && symbol->has_constant_value;
}

const ConstantValue *symbol_constant_value(const Symbol *symbol) {
    return symbol != NULL && symbol->has_constant_value ? &symbol->constant_value : NULL;
}

size_t symbol_line(const Symbol *symbol) {
    return symbol != NULL ? symbol->line : 0u;
}

size_t symbol_column(const Symbol *symbol) {
    return symbol != NULL ? symbol->column : 0u;
}

size_t symbol_parameter_count(const Symbol *symbol) {
    return symbol != NULL && symbol->kind == SYMBOL_FUNCTION ? symbol->parameter_count : 0u;
}

const char *symbol_parameter_name(const Symbol *symbol, size_t index) {
    if (symbol == NULL || symbol->kind != SYMBOL_FUNCTION || index >= symbol->parameter_count) {
        return NULL;
    }
    return symbol->parameters[index].name;
}

const Type *symbol_parameter_type(const Symbol *symbol, size_t index) {
    if (symbol == NULL || symbol->kind != SYMBOL_FUNCTION || index >= symbol->parameter_count) {
        return NULL;
    }
    return &symbol->parameters[index].type;
}

const char *symbol_kind_name(SymbolKind kind) {
    switch (kind) {
        case SYMBOL_VARIABLE:   return "Variable";
        case SYMBOL_CONSTANT:   return "Constant";
        case SYMBOL_PARAMETER:  return "Parameter";
        case SYMBOL_FUNCTION:   return "Function";
        default:                return "<invalid-kind>";
    }
}

static void print_symbol_parameters(FILE *stream, const Symbol *symbol) {
    size_t i;
    (void)fprintf(stream, "(");
    for (i = 0u; i < symbol->parameter_count; ++i) {
        if (i > 0u) {
            (void)fprintf(stream, ", ");
        }
        (void)fprintf(stream, "%s: ", symbol->parameters[i].name);
        type_print(stream, &symbol->parameters[i].type);
    }
    (void)fprintf(stream, ")");
}

void symbol_print(FILE *stream, const Symbol *symbol) {
    if (stream == NULL || symbol == NULL) {
        return;
    }
    (void)fprintf(stream, "%s | %s", symbol->name, symbol_kind_name(symbol->kind));
    if (symbol->kind == SYMBOL_FUNCTION) {
        print_symbol_parameters(stream, symbol);
        (void)fprintf(stream, " -> ");
        type_print(stream, &symbol->type);
    } else {
        (void)fprintf(stream, " | ");
        type_print(stream, &symbol->type);
    }
    (void)fprintf(stream, " | scope=%s | mutable=%s | initialized=%s",
                  symbol_declaring_scope(symbol),
                  symbol->is_mutable ? "yes" : "no",
                  symbol->is_initialized ? "yes" : "no");
    if (symbol->has_constant_value) {
        (void)fprintf(stream, " | constant-value=");
        constant_value_print(stream, &symbol->constant_value);
    }
    (void)fprintf(stream, " | declared-at=%zu:%zu\n", symbol->line, symbol->column);
}

static void print_scope(FILE *stream, const Scope *scope) {
    size_t i;
    const Scope *child;
    (void)fprintf(stream, "\n[Scope %s | id=%zu | depth=%zu]\n",
                  scope->name, scope->id, scope->depth);
    for (i = 0u; i < scope->bucket_count; ++i) {
        const Symbol *symbol = scope->buckets[i];
        while (symbol != NULL) {
            (void)fprintf(stream, "  ");
            symbol_print(stream, symbol);
            symbol = symbol->next_in_bucket;
        }
    }
    child = scope->first_child;
    while (child != NULL) {
        print_scope(stream, child);
        child = child->next_sibling;
    }
}

void symbol_table_print(FILE *stream, const SymbolTable *table) {
    if (stream == NULL || table == NULL || !table->initialized || table->global_scope == NULL) {
        return;
    }
    (void)fprintf(stream, "========== ZARA COMPILER SYMBOL TABLE ==========\n");
    print_scope(stream, table->global_scope);
    (void)fprintf(stream, "================================================\n");
}

const char *symbol_table_status_name(SymbolTableStatus status) {
    switch (status) {
        case ST_OK:                 return "OK";
        case ST_INVALID_ARGUMENT:  return "Invalid argument";
        case ST_OUT_OF_MEMORY:     return "Out of memory";
        case ST_DUPLICATE_SYMBOL:  return "Duplicate symbol";
        case ST_NOT_FOUND:         return "Symbol not found";
        case ST_WRONG_SYMBOL_KIND: return "Wrong symbol kind";
        case ST_TYPE_MISMATCH:     return "Type mismatch";
        case ST_INVALID_OPERATION: return "Invalid operation";
        default:                   return "Unknown status";
    }
}
