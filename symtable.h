/**
 * Implementace překladače imperativního jazyka IFJ26
 * IFJ 2026/27
 *
 * Interface of the table of symbols (AVL tree) and the stack of scopes.
 *
 * @author xantalm00 <Jméno Příjmení>
 */
#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>

// Data type of a symbol / expression
typedef enum {
    TYPE_STRING,
    TYPE_INT,
    TYPE_DOUBLE,
    TYPE_UNIT,
    TYPE_UNKNOWN,   // not known yet (type is not given and not derived)
    TYPE_ANY,       // any type (parameter of built-in functions)
    TYPE_BOOL
} valType;

// Kind of a symbol
typedef enum { 
    SYM_VAR, 
    SYM_VAL,
    SYM_FUNC, 
    SYM_PARAM 
} symKind;

// Node of the AVL tree = one symbol
typedef struct symNode {
    char *name;     // Key
    symKind kind;   
    valType type;
    bool defined;
    bool isMain;    
    bool explicitReturnType;
    bool isBuiltIn;
    int paramCount;
    valType *paramTypes;

    struct symNode *left;
    struct symNode *right;
    int height;
} symNodeS;

// Table of symbols
typedef struct {
    symNodeS *root;
} symTableS;

// One scope (block) on the stack
typedef struct scopeNode {
    symTableS table;
    struct scopeNode *next; // outer scope
} scopeNodeS;

// Stack of scopes, top is the innermost block
typedef struct {
    scopeNodeS *top;
} scopeStackS;
/**
 * @brief Initializes an empty table.
 *
 * @param t table
 */
void symTableInit(symTableS *t);

/**
 * @brief Inserts a symbol (variable, val, parameter) and rebalances the tree.
 *
 * @param t    table
 * @param name name of the symbol (it is copied)
 * @param kind kind of the symbol
 * @param type data type of the symbol
 * @return 0 on success, ERR_SEM_REDEF if the name already exists,
 *         ERR_INTERNAL on memory allocation failure
 */
int symTableInsert(symTableS *t, const char *name, symKind kind, valType type);

/**
 * @brief Inserts a function together with its signature.
 *
 * @param t              table of functions
 * @param name           name of the function (it is copied)
 * @param returnType     return type
 * @param paramCount     number of parameters
 * @param paramTypes     types of parameters (array is copied), NULL if none
 * @param explicitReturn return type is given in code
 * @param isBultIn       built-in function
 * @param isMain         function has annotation @main
 * @return 0 on success, ERR_SEM_REDEF if the function already exists,
 *         ERR_INTERNAL on memory allocation failure
 */
int symTableInsertFunc(symTableS *t, const char *name,
                        valType returnType, int paramCount,
                        const valType *paramTypes, bool explicitReturn,
                        bool isBultIn, bool isMain);

/**
 * @brief Inserts all built-in functions of IFJ26 to the table.
 *
 * @param t table of functions
 * @return 0 on success, otherwise error code of symTableInsertFunc
 */
int symTableAddBuiltIns(symTableS *t);

/**
 * @brief Finds a symbol by name.
 *
 * @param t    table
 * @param name searched name
 * @return pointer to the node, NULL if the name is not in the table
 */
symNodeS *symTableLookUp(symTableS *t, const char *name);

/**
 * @brief Frees all nodes of the table, the table is empty after it.
 *
 * @param t table
 */
void symTableFree(symTableS *t);

/* ---------------------------- Stack of scopes ---------------------------- */

/**
 * @brief Initializes an empty stack of scopes.
 *
 * @param s stack
 */
void scopeStackInit(scopeStackS *s);

/**
 * @brief Checks if there is no open scope.
 *
 * @param s stack
 * @return true if the stack is empty
 */
bool scopeStackEmpty(scopeStackS *s);

/**
 * @brief Opens a new scope with an empty table (start of a block).
 *
 * @param s stack
 * @return 0 on success, ERR_INTERNAL on memory allocation failure
 */
int scopeStackPush(scopeStackS *s);

/**
 * @brief Inserts a symbol to the current (innermost) scope.
 *
 * @param s    stack
 * @param name name of the symbol
 * @param kind kind of the symbol
 * @param type data type of the symbol
 * @return 0 on success, ERR_SEM_REDEF if the name exists in this scope,
 *         ERR_INTERNAL if no scope is open or allocation failed
 */
int scopeStackInsert(scopeStackS *s, const char *name, symKind kind, valType type);

/**
 * @brief Finds a symbol, searches from the innermost scope to the outermost.
 *
 * @param s    stack
 * @param name searched name
 * @return pointer to the node, NULL if the symbol is not defined
 */
symNodeS *scopeStackLookUp(scopeStackS *s, const char *name);

/**
 * @brief Closes the current scope (end of a block) and frees its table.
 *
 * @param s stack
 */
void scopeStackPop(scopeStackS *s);

/**
 * @brief Closes and frees all scopes.
 *
 * @param s stack
 */
void scopeStackFree(scopeStackS *s);
#endif