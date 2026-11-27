/**
 * Implementace překladače imperativního jazyka IFJ26
 * IFJ 2026/27
 *
 * Implementation of expression parser.
 *
 * @author xadamo04 Dmitrii Adamovich
*/
#include "ast.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include "exprParser.h"
#include "token.h"
#include "error.h"
// clang-format off
//                un±!   */    +-    rel   eq    &&    ||    (     )     i     $
static const int precTable[PREC_COUNT][PREC_COUNT] = {
    /* ±(un),! */ { L,    G,    G,    G,    G,    G,    G,    L,    G,    L,    G   },
    /* * /     */ { L,    G,    G,    G,    G,    G,    G,    L,    G,    L,    G   },
    /* + -     */ { L,    L,    G,    G,    G,    G,    G,    L,    G,    L,    G   },
    /* rel     */ { L,    L,    L,    ERR,  G,    G,    G,    L,    G,    L,    G   },
    /* eq      */ { L,    L,    L,    L,    ERR,  G,    G,    L,    G,    L,    G   },
    /* &&      */ { L,    L,    L,    L,    L,    G,    G,    L,    G,    L,    G   },
    /* ||      */ { L,    L,    L,    L,    L,    L,    G,    L,    G,    L,    G   },
    /* (       */ { L,    L,    L,    L,    L,    L,    L,    L,    EQ,   L,    ERR },
    /* )       */ { ERR,  G,    G,    G,    G,    G,    G,    ERR,  G,    ERR,  G   },
    /* i       */ { ERR,  G,    G,    G,    G,    G,    G,    ERR,  G,    ERR,  G   },
    /* $       */ { L,    L,    L,    L,    L,    L,    L,    L,    ERR,  L,    END },
};
// clang-format on

// [AI] Claude (Anthropic): stack, main loop and reductions of the precedence
// analysis (originally without AST), prompt: "Napis precedencnu analyzu podla
// mojej tabulky, zatial bez AST, a pripoj ju k parseru."
// Building of AST in the analysis was written by the author, not by AI:
// fields ast and terminal of stack items, leaves for operands in the main
// loop, AST nodes in reduce() and returning the root through out parameter.

// Kind of item on the precedence stack
typedef enum {
    ITEM_TERM,  // terminal (operator, operand, parenthesis, $)
    ITEM_EXPR,  // nonterminal E (already reduced expression)
    ITEM_MARK   // marker '<' (start of handle)
} itemKind;

// Item on the precedence stack
typedef struct {
    itemKind kind;
    precIndex prec;  // row/column of table, valid for ITEM_TERM
    astNode *ast;    // pointer to AST node (for operand i)
    tokenType terminal;  // token type of terminal (for ITEM_TERM)
} stackItem;

// Precedence stack implemented as dynamic array
typedef struct {
    stackItem *items;
    int top;  // index of top item, -1 if empty
    int capacity;
} precStack;

#define PREC_STACK_INIT 16

// Initializes an empty precedence stack, ERR_INTERNAL if malloc failed
static int stackInit(precStack *s) {
    s->items = malloc(PREC_STACK_INIT * sizeof(stackItem));
    if (s->items == NULL)
        return ERR_INTERNAL;
    s->top = -1;
    s->capacity = PREC_STACK_INIT;
    return 0;
}

// Frees the memory of the precedence stack
static void stackFree(precStack *s) {
    free(s->items);
    s->items = NULL;
    s->top = -1;
    s->capacity = 0;
}

// Makes place for one more item
static int stackGrow(precStack *s) {
    if (s->top + 1 < s->capacity)
        return 0;
    stackItem *bigger = realloc(s->items, 2 * s->capacity * sizeof(stackItem));
    if (bigger == NULL)
        return ERR_INTERNAL;
    s->items = bigger;
    s->capacity *= 2;
    return 0;
}

// Pushes one item (terminal, nonterminal E or marker) to the stack
static int stackPush(precStack *s, itemKind kind, precIndex prec, astNode *ast, tokenType terminal) {
    if (stackGrow(s) != 0)
        return ERR_INTERNAL;
    s->top++;
    s->items[s->top].kind = kind;
    s->items[s->top].prec = prec;
    s->items[s->top].ast = ast;
    s->items[s->top].terminal = terminal;
    return 0;
}

// Index of the topmost terminal (nonterminals E are skipped)
static int stackTopTerminal(precStack *s) {
    for (int i = s->top; i >= 0; i--) {
        if (s->items[i].kind == ITEM_TERM)
            return i;
    }
    return -1;
}

// Inserts marker '<' right after the topmost terminal
// ($ E + becomes $ E + <, $ E becomes $ < E)
static int stackInsertMark(precStack *s) {
    int t = stackTopTerminal(s);
    if (t < 0)
        return ERR_SYN;
    if (stackGrow(s) != 0)
        return ERR_INTERNAL;
    for (int i = s->top; i > t; i--)
        s->items[i + 1] = s->items[i];
    s->items[t + 1].kind = ITEM_MARK;
    s->items[t + 1].prec = PREC_DOLLAR;
    s->items[t + 1].ast = NULL;
    s->items[t + 1].terminal = TOKEN_EOF;
    s->top++;
    return 0;
}

// Is it a binary operator (E op E)
static bool isBinaryPrec(precIndex prec) {
    switch (prec) {
    case PREC_MUL_DIV:
    case PREC_PLUS_MINUS:
    case PREC_REL:
    case PREC_EQ:
    case PREC_AND:
    case PREC_OR:
        return true;
    default:
        return false;
    }
}

// Is the item a terminal with the given index to the precedence table
static bool isTerm(stackItem *it, precIndex prec) {
    return it->kind == ITEM_TERM && it->prec == prec;
}

// Reduces the handle (everything after the last marker) to E.
// Rules: E -> i | -E | +E | !E | E op E | (E) | ()
static int reduce(precStack *s) {
    // Find the last marker
    int m = s->top;
    while (m >= 0 && s->items[m].kind != ITEM_MARK)
        m--;
    if (m < 0)
        return ERR_SYN;

    stackItem *h = &s->items[m + 1];  // handle
    int n = s->top - m;               // length of handle
    bool ok = false;
    astNode *node = NULL;

    if (n == 1) {
        // E -> i
        ok = isTerm(&h[0], PREC_ID);
        node = h[0].ast;
    } else if (n == 2) {
        // E -> -E | +E | !E
        if (isTerm(&h[0], PREC_UNARY) && h[1].kind == ITEM_EXPR) {
            ok = true;
            node = astNew(AST_UNOP, NULL);
            if (node != NULL){
                node->op = h[0].terminal;
                node->left = h[1].ast;
            }
        }
        // E -> ()
        else if (isTerm(&h[0], PREC_LPAREN) && isTerm(&h[1], PREC_RPAREN)) {
            ok = true;
            node= astNew(AST_LITERAL, NULL);
            if (node != NULL)
                node->op = TOKEN_UNIT;
        }
    } else if (n == 3) {
        // E -> E op E
        if (h[0].kind == ITEM_EXPR && h[1].kind == ITEM_TERM &&
            isBinaryPrec(h[1].prec) && h[2].kind == ITEM_EXPR) {
            ok = true;
            node = astNew(AST_BINOP, NULL);
            if (node != NULL) {
                node->op = h[1].terminal;
                node->left = h[0].ast;
                node->right = h[2].ast;
            }
        }
        // E -> (E)
        else if (isTerm(&h[0], PREC_LPAREN) && h[1].kind == ITEM_EXPR &&
                 isTerm(&h[2], PREC_RPAREN)) {
            ok = true;
            node = h[1].ast;
        }
    }
    if (!ok)
        return ERR_SYN;
    if (node == NULL)
        return ERR_INTERNAL;

    // Replace marker and handle with E
    s->top = m;
    s->items[m].kind = ITEM_EXPR;
    s->items[m].prec = PREC_DOLLAR;
    s->items[m].ast = node;
    return 0;
}

// Converts token to index of precedence table.
// prevOperand: previous token was an operand or ')' (minus is then binary).
// parenDepth: number of open parentheses in this expression, unmatched ')'
// ends the expression (e.g. end of argument list).
static precIndex tokenToPrec(tokenType type, bool prevOperand, int parenDepth) {
    switch (type) {
    case TOKEN_PLUS:
    case TOKEN_MINUS:
        return prevOperand ? PREC_PLUS_MINUS : PREC_UNARY;
    case TOKEN_NOT:
        return PREC_UNARY;
    case TOKEN_MUL:
    case TOKEN_DIV:
        return PREC_MUL_DIV;
    case TOKEN_LESS:
    case TOKEN_LESS_EQUAL:
    case TOKEN_GREATER:
    case TOKEN_GREATER_EQUAL:
        return PREC_REL;
    case TOKEN_EQUAL:
    case TOKEN_NOT_EQUAL:
        return PREC_EQ;
    case TOKEN_AND:
        return PREC_AND;
    case TOKEN_OR:
        return PREC_OR;
    case TOKEN_LPAREN:
        return PREC_LPAREN;
    case TOKEN_RPAREN:
        return parenDepth > 0 ? PREC_RPAREN : PREC_DOLLAR;
    case TOKEN_ID:
    case TOKEN_NUM:
    case TOKEN_DOUBLE_NUM:
    case TOKEN_STRING:
    case TOKEN_TRUE:
    case TOKEN_FALSE:
        return PREC_ID;
    default:
        // Token is not part of an expression (then, do, EOL, ...)
        return PREC_DOLLAR;
    }
}

#ifdef EXPR_DEBUG
// Prints the stack to stderr, e.g. "$ < E + < E *"
static void stackPrint(precStack *s) {
    static const char *names[PREC_COUNT] = {"un", "*/", "+-", "rel", "eq", "&&",
                                            "||", "(",  ")",  "i",   "$"};
    for (int i = 0; i <= s->top; i++) {
        if (s->items[i].kind == ITEM_MARK)
            fprintf(stderr, "< ");
        else if (s->items[i].kind == ITEM_EXPR)
            fprintf(stderr, "E ");
        else
            fprintf(stderr, "%s ", names[s->items[i].prec]);
    }
    fprintf(stderr, "\n");
}
#endif

// Main loop of precedence analysis, first may be NULL
static int precAnalysis(parserS *p, const tokenS *first, astNode **out) {
    precStack s;
    if (stackInit(&s) != 0)
        return ERR_INTERNAL;

    int result = stackPush(&s, ITEM_TERM, PREC_DOLLAR, NULL, TOKEN_EOF);
    bool useFirst = (first != NULL);
    bool prevOperand = false;
    int parenDepth = 0;

    while (result == 0) {
        astNode *leaf = NULL;
        tokenType inType = useFirst ? first->type : p->current.type;
        precIndex in = tokenToPrec(inType, prevOperand, parenDepth);
        int t = stackTopTerminal(&s);
        if (t < 0) {
            result = ERR_SYN;
            break;
        }
#ifdef EXPR_DEBUG
        stackPrint(&s);
#endif

        int action = precTable[s.items[t].prec][in];
        if (action == END) {
            // Stack must be "$ E", otherwise the expression is empty
            if (!(s.top == 1 && s.items[1].kind == ITEM_EXPR))
                result = ERR_SYN;
            else if (out != NULL)
                *out = s.items[1].ast;
            break;
        }
        if (action == ERR) {
            result = ERR_SYN;
            break;
        }
        if (action == G) {
            result = reduce(&s);
            continue;
        }

        // L (shift with marker) or EQ (shift without marker)
        if (action == L)
            result = stackInsertMark(&s);
        if (result == 0){

            if (in == PREC_ID){
                const char *text = useFirst ? first->stringValue : p->current.stringValue;
                if (inType == TOKEN_ID){
                    leaf = astNew(AST_ID, text);
                }
                else if (inType == TOKEN_TRUE){
                    leaf = astNew(AST_LITERAL, p->current.stringValue);
                }
                else if (inType == TOKEN_FALSE){
                    leaf = astNew(AST_LITERAL, p->current.stringValue);
                }
                else{
                    leaf = astNew(AST_LITERAL, text);
                }
                if (leaf == NULL){
                    result = ERR_INTERNAL;
                    break;
                }
                if (inType != TOKEN_ID)
                    leaf->op = inType;
            }
            result = stackPush(&s, ITEM_TERM, in, leaf, inType);
        }
        if (result != 0)
            break;

        // Consume input token
        if (in == PREC_LPAREN)
            parenDepth++;
        else if (in == PREC_RPAREN)
            parenDepth--;
        prevOperand = (in == PREC_ID || in == PREC_RPAREN);
        if (useFirst)
            useFirst = false;  // p->current is already the next token
        else
            result = advance(p);
        if (result == 0 && leaf != NULL && leaf->kind == AST_ID && p->current.type == TOKEN_LPAREN) {
            leaf->kind = AST_CALL;
            result = advance(p);
            if (result == 0)
                result = parseCallArgs(p, leaf);
        }

    }

    stackFree(&s);
    return result;
}

// Parses an expression from the current token, its AST is returned in *out
int parseExpression(parserS *p, astNode **out) {
    return precAnalysis(p, NULL, out);
}

// Parses an expression whose first token (first) was already read
// by the parser, its AST is returned in *out
int parseExpressionFrom(parserS *p, const tokenS *first , astNode **out) {
    return precAnalysis(p, first, out);
}