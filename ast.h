/**
 * Implementace překladače imperativního jazyka IFJ26
 * IFJ 2026/27
 *
 * ast nodes
 *
 * @author xsvobol01 <Jméno Příjmení>
 */

// [AI] Claude (Anthropic): node kinds, fields of the node and interface of
// the AST module, prompt: "Napis zaklad pre AST na zaklade uz napisanych
// funkcii a s ohladom na specifika jazyka IFJ26."

#ifndef AST_H
#define AST_H

#include <stdbool.h>
#include "scanner.h"
#include "symtable.h"

// Kind of AST node
typedef enum {
    AST_PROGRAM,  // left = first function (list by next)
    AST_FUNC,     // name, declType = return type, isMain,
                  // left = first parameter (list), right = body
                  // (body is AST_BLOCK or an expression/call for one-line body)
    AST_PARAM,    // name, declType
    AST_BLOCK,    // left = first statement (list by next)
    AST_VAR,      // name, declType (TYPE_UNKNOWN if not given), left = value
    AST_VAL,      // name, declType (TYPE_UNKNOWN if not given), left = value
    AST_ASSIGN,   // name, left = value
    AST_CALL,     // name of function, left = first argument (list by next)
    AST_IF,       // left = condition, right = then block,
                  // third = else block (NULL if there is no else; else if is a block with one AST_IF)
    AST_WHILE,    // left = condition, right = body block
    AST_RETURN,   // left = value or NULL
    AST_BINOP,    // op = operator token, left, right
    AST_UNOP,     // op = operator token (- + !), left = operand
    AST_LITERAL,  // op = TOKEN_NUM / TOKEN_DOUBLE_NUM / TOKEN_STRING /
                  // TOKEN_TRUE / TOKEN_FALSE / TOKEN_UNIT (literal ()),
                  // name = text of the literal (NULL for (), true, false)
    AST_ID        // name of variable
} astKind;


// Node of abstract syntax tree
typedef struct astNode {
    astKind kind;
    tokenType op;          // operator or type of literal
    char *name;            // name of ID/function/variable or text of literal
    valType declType;      // declared type, TYPE_UNKNOWN if not given
    valType exprType;
    bool isMain;           // function has annotation @main

    struct astNode *left;  // first child
    struct astNode *right; // second child
    struct astNode *third; // third child (else block)
    struct astNode *next;  // next item in a list (statements, arguments, ...)

    struct astNode *allNext; // internal: list of all nodes for astFreeAll
} astNode;

/**
 * Creates a new node of given kind, all other fields are empty.
 * name is copied (may be NULL).
 * Returns NULL if allocation failed.
 */
astNode *astNew(astKind kind, const char *name);

/**
 * Appends node at the end of the list starting at *first.
 */
void astAppend(astNode **first, astNode *node);

/**
 * Frees all nodes created by astNew (also after an error in the middle
 * of parsing, so parser does not have to free nodes itself).
 */
void astFreeAll(void);

/**
 * Prints the tree to stderr (for debugging).
 */
void astPrint(const astNode *node, int depth);

#endif // AST_H
