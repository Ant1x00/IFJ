/**
 * Implementace překladače imperativního jazyka IFJ26
 * IFJ 2026/27
 *
 * Abstract syntax tree: creating, freeing and printing nodes.
 *
 * @author xadamo04 Dmitrii Adamovich
 */

// [AI] Claude (Anthropic): whole module, prompt: "Napis zaklad pre AST na
// zaklade uz napisanych funkcii a s ohladom na specifika jazyka IFJ26."

#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// List of all created nodes, so everything can be freed at once
static astNode *allNodes = NULL;

// Creates a new node of the given kind with a copy of name (may be NULL),
// returns NULL if the allocation failed
astNode *astNew(astKind kind, const char *name) {
    astNode *n = calloc(1, sizeof(astNode));
    if (n == NULL)
        return NULL;
    n->kind = kind;
    n->declType = TYPE_UNKNOWN;
    n->exprType = TYPE_UNKNOWN;  // set by the semantic analysis (0 would mean String)
    if (name != NULL) {
        n->name = malloc(strlen(name) + 1);
        if (n->name == NULL) {
            free(n);
            return NULL;
        }
        strcpy(n->name, name);
    }
    // Remember node for astFreeAll
    n->allNext = allNodes;
    allNodes = n;
    return n;
}

// Appends node to the end of the list that starts at *first
void astAppend(astNode **first, astNode *node) {
    if (*first == NULL) {
        *first = node;
        return;
    }
    astNode *last = *first;
    while (last->next != NULL)
        last = last->next;
    last->next = node;
}

// Frees all nodes created by astNew (the whole AST at once)
void astFreeAll(void) {
    while (allNodes != NULL) {
        astNode *n = allNodes;
        allNodes = n->allNext;
        free(n->name);
        free(n);
    }
}

// Names of node kinds for printing
static const char *kindName(astKind k) {
    switch (k) {
    case AST_PROGRAM: return "PROGRAM";
    case AST_FUNC:    return "FUNC";
    case AST_PARAM:   return "PARAM";
    case AST_BLOCK:   return "BLOCK";
    case AST_VAR:     return "VAR";
    case AST_VAL:     return "VAL";
    case AST_ASSIGN:  return "ASSIGN";
    case AST_CALL:    return "CALL";
    case AST_IF:      return "IF";
    case AST_WHILE:   return "WHILE";
    case AST_RETURN:  return "RETURN";
    case AST_BINOP:   return "BINOP";
    case AST_UNOP:    return "UNOP";
    case AST_LITERAL: return "LITERAL";
    case AST_ID:      return "ID";
    }
    return "?";
}

// Text of an operator token for printing
static const char *opName(tokenType t) {
    switch (t) {
    case TOKEN_PLUS:          return "+";
    case TOKEN_MINUS:         return "-";
    case TOKEN_MUL:           return "*";
    case TOKEN_DIV:           return "/";
    case TOKEN_LESS:          return "<";
    case TOKEN_LESS_EQUAL:    return "<=";
    case TOKEN_GREATER:       return ">";
    case TOKEN_GREATER_EQUAL: return ">=";
    case TOKEN_EQUAL:         return "==";
    case TOKEN_NOT_EQUAL:     return "!=";
    case TOKEN_AND:           return "&&";
    case TOKEN_OR:            return "||";
    case TOKEN_NOT:           return "!";
    case TOKEN_NUM:           return "Int";
    case TOKEN_DOUBLE_NUM:    return "Double";
    case TOKEN_STRING:        return "String";
    case TOKEN_TRUE:          return "true";
    case TOKEN_FALSE:         return "false";
    case TOKEN_UNIT:          return "()";
    default:                  return "?";
    }
}

// Debug print of the (sub)tree to stderr, depth = level of indentation
void astPrint(const astNode *node, int depth) {
    for (; node != NULL; node = node->next) {
        fprintf(stderr, "%*s%s", depth * 2, "", kindName(node->kind));
        if (node->kind == AST_BINOP || node->kind == AST_UNOP ||
            node->kind == AST_LITERAL)
            fprintf(stderr, " %s", opName(node->op));
        if (node->name != NULL)
            fprintf(stderr, " '%s'", node->name);
        if (node->declType != TYPE_UNKNOWN)
            fprintf(stderr, " : type %d", node->declType);
        if (node->isMain)
            fprintf(stderr, " @main");
        fprintf(stderr, "\n");

        astPrint(node->left, depth + 1);
        astPrint(node->right, depth + 1);
        astPrint(node->third, depth + 1);
    }
}
