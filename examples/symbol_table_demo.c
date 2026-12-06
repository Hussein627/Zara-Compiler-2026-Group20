#include "symbol_table.h"

#include <stdio.h>

static int report_status(const char *operation, SymbolTableStatus status,
                         const char *error) {
    if (status != ST_OK) {
        fprintf(stderr, "[ERROR] %s: %s (%s)\n", operation,
                error != NULL && error[0] != '\0' ? error : "No additional detail",
                symbol_table_status_name(status));
        return 0;
    }
    printf("[OK] %s\n", operation);
    return 1;
}

int main(void) {
    SymbolTable table;
    SymbolTableStatus status;
    char error[SYMBOL_TABLE_ERROR_CAPACITY] = {0};
    Type integer_type = type_make(TYPE_INTEGER);
    Type float_type = type_make(TYPE_FLOAT);
    Type string_type = type_make(TYPE_STRING);
    Type void_type = type_make(TYPE_VOID);
    Type marks_type = type_make(TYPE_VOID);
    Type history_type = type_make(TYPE_VOID);
    ConstantValue max_students = constant_integer(120);
    ConstantValue app_name;
    Symbol *found;

    if (!type_make_array(&marks_type, &integer_type, true, 5u)) {
        fprintf(stderr, "Could not construct Array<Integer, 5>.\n");
        return 1;
    }
    if (!type_make_stack(&history_type, &string_type)) {
        fprintf(stderr, "Could not construct Stack<String>.\n");
        type_destroy(&marks_type);
        return 1;
    }
    if (!constant_string(&app_name, "Zara Compiler")) {
        fprintf(stderr, "Could not construct string constant.\n");
        type_destroy(&marks_type);
        type_destroy(&history_type);
        return 1;
    }

    status = symbol_table_init(&table, SYMBOL_TABLE_DEFAULT_BUCKET_COUNT,
                               error, sizeof(error));
    if (!report_status("Initialize symbol table", status, error)) {
        constant_value_destroy(&app_name);
        type_destroy(&marks_type);
        type_destroy(&history_type);
        return 1;
    }

    puts("\n--- 1. Declare global variables and collections ---");
    status = symbol_declare_variable(&table, "age", &integer_type, true, true,
                                     1u, 1u, NULL, error, sizeof(error));
    if (!report_status("Declare global integer age", status, error)) goto cleanup;

    status = symbol_declare_variable(&table, "salary", &float_type, true, false,
                                     2u, 1u, NULL, error, sizeof(error));
    if (!report_status("Declare global float salary", status, error)) goto cleanup;

    status = symbol_declare_variable(&table, "studentName", &string_type, true, true,
                                     3u, 1u, NULL, error, sizeof(error));
    if (!report_status("Declare global string studentName", status, error)) goto cleanup;

    status = symbol_declare_variable(&table, "marks", &marks_type, true, true,
                                     4u, 1u, NULL, error, sizeof(error));
    if (!report_status("Declare fixed-size integer array marks", status, error)) goto cleanup;

    status = symbol_declare_variable(&table, "history", &history_type, true, true,
                                     5u, 1u, NULL, error, sizeof(error));
    if (!report_status("Declare string stack history", status, error)) goto cleanup;

    status = symbol_declare_constant(&table, "MAX_STUDENTS", &integer_type,
                                     &max_students, 6u, 1u, NULL,
                                     error, sizeof(error));
    if (!report_status("Declare constant MAX_STUDENTS", status, error)) goto cleanup;

    status = symbol_declare_constant(&table, "APPLICATION_NAME", &string_type,
                                     &app_name, 7u, 1u, NULL,
                                     error, sizeof(error));
    if (!report_status("Declare constant APPLICATION_NAME", status, error)) goto cleanup;

    puts("\n--- 2. Declare a function and its signature ---");
    {
        ParameterSpec parameters[2];
        parameters[0].name = "basicPay";
        parameters[0].type = &float_type;
        parameters[1].name = "bonus";
        parameters[1].type = &float_type;

        status = symbol_declare_function(&table, "calculatePay", &float_type,
                                         parameters, 2u, 10u, 1u, NULL,
                                         error, sizeof(error));
        if (!report_status("Declare calculatePay(Float, Float) -> Float",
                           status, error)) goto cleanup;
    }

    puts("\n--- 3. Enter function scope and declare parameters/locals ---");
    status = symbol_scope_enter(&table, "calculatePay", SCOPE_FUNCTION,
                               error, sizeof(error));
    if (!report_status("Enter calculatePay function scope", status, error)) goto cleanup;

    status = symbol_declare_parameter(&table, "basicPay", &float_type,
                                      10u, 20u, NULL, error, sizeof(error));
    if (!report_status("Declare parameter basicPay", status, error)) goto cleanup;

    status = symbol_declare_parameter(&table, "bonus", &float_type,
                                      10u, 35u, NULL, error, sizeof(error));
    if (!report_status("Declare parameter bonus", status, error)) goto cleanup;

    status = symbol_declare_variable(&table, "totalPay", &float_type, true, false,
                                     11u, 5u, NULL, error, sizeof(error));
    if (!report_status("Declare local variable totalPay", status, error)) goto cleanup;

    puts("\n--- 4. Enter nested block and demonstrate shadowing ---");
    status = symbol_scope_enter(&table, "if_block", SCOPE_BLOCK,
                                error, sizeof(error));
    if (!report_status("Enter nested if block", status, error)) goto cleanup;

    status = symbol_declare_variable(&table, "age", &float_type, true, true,
                                     13u, 9u, NULL, error, sizeof(error));
    if (!report_status("Declare local float age (shadows global integer age)",
                       status, error)) goto cleanup;

    found = symbol_lookup(&table, "age");
    printf("Lookup 'age' inside block resolves to type: ");
    type_print(stdout, symbol_type(found));
    printf("; declared in scope: %s\n", symbol_declaring_scope(found));

    status = symbol_scope_leave(&table, error, sizeof(error));
    if (!report_status("Leave nested if block", status, error)) goto cleanup;

    found = symbol_lookup(&table, "age");
    printf("Lookup 'age' after leaving block resolves to type: ");
    type_print(stdout, symbol_type(found));
    printf("; declared in scope: %s\n", symbol_declaring_scope(found));

    status = symbol_scope_leave(&table, error, sizeof(error));
    if (!report_status("Leave calculatePay function scope", status, error)) goto cleanup;

    puts("\n--- 5. Search and retrieve symbols ---");
    found = symbol_lookup(&table, "salary");
    if (found != NULL) {
        puts("Found symbol 'salary':");
        symbol_print(stdout, found);
    } else {
        puts("Symbol 'salary' was not found.");
    }

    found = symbol_lookup(&table, "unknownVariable");
    printf("Search for unknownVariable: %s\n", found != NULL ? "FOUND" : "NOT FOUND");

    puts("\n--- 6. Check assignments (semantic type and mutability checks) ---");
    status = symbol_check_assignment(&table, "salary", &float_type,
                                     18u, 1u, error, sizeof(error));
    if (!report_status("Accept Float assignment to salary", status, error)) goto cleanup;

    status = symbol_check_assignment(&table, "salary", &string_type,
                                     19u, 1u, error, sizeof(error));
    (void)report_status("Reject String assignment to Float salary", status, error);

    status = symbol_check_assignment(&table, "MAX_STUDENTS", &integer_type,
                                     19u, 1u, error, sizeof(error));
    (void)report_status("Reject assignment to constant MAX_STUDENTS", status, error);

    puts("\n--- 7. Validate function calls ---");
    {
        Type correct_arguments[2] = {float_type, float_type};
        Type wrong_arguments[2] = {integer_type, float_type};
        Symbol *called_function = NULL;

        status = symbol_check_function_call(&table, "calculatePay",
                                            correct_arguments, 2u,
                                            &called_function, error, sizeof(error));
        if (report_status("Accept calculatePay(Float, Float)", status, error)) {
            printf("Function return type: ");
            type_print(stdout, symbol_type(called_function));
            putchar('\n');
        }

        status = symbol_check_function_call(&table, "calculatePay",
                                            wrong_arguments, 2u,
                                            NULL, error, sizeof(error));
        (void)report_status("Reject calculatePay(Integer, Float)", status, error);
    }

    puts("\n--- 8. Detect duplicate declarations ---");
    status = symbol_declare_variable(&table, "age", &integer_type, true, false,
                                     20u, 1u, NULL, error, sizeof(error));
    (void)report_status("Attempt to redeclare global age", status, error);

    puts("\n--- 9. Print complete symbol table and scope tree ---");
    symbol_table_print(stdout, &table);

cleanup:
    puts("\n--- Cleanup ---");
    symbol_table_destroy(&table);
    constant_value_destroy(&app_name);
    type_destroy(&marks_type);
    type_destroy(&history_type);
    puts("Symbol table and owned memory destroyed.");

    /* void_type is retained here to make the Void type visible in the demo API. */
    (void)void_type;
    return 0;
}
