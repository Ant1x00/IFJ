/**
 * Implementace překladače imperativního jazyka IFJ26
 * IFJ 2026/27
 *
 * Implementation of expression parser.
 *
 * @author xadamo04 Dmitrii Adamovich
*/

#ifndef EXPR_PARSER
#define EXPR_PARSER

#include "parser.h"
#include "ast.h"

typedef enum {
    ERR,  // error
    G,  // greater >
    L,  // less  <
    EQ, // equal ==
    END // end of expression
} Precedence_Letter;
// [AI] Claude (Anthropic): indexes of precedence table in order of its rows,
// prompt: "Sprav enum indexov precedencnej tabulky v poradi jej riadkov."
// Index of row/column in precedence table (order must match precTable)
typedef enum {
    PREC_UNARY,       // unary + -, !
    PREC_MUL_DIV,     // * /
    PREC_PLUS_MINUS,  // binary + -
    PREC_REL,         // < <= > >=
    PREC_EQ,          // == !=
    PREC_AND,         // &&
    PREC_OR,          // ||
    PREC_LPAREN,      // (
    PREC_RPAREN,      // )
    PREC_ID,          // ID, literals, true, false
    PREC_DOLLAR,      // bottom of stack / end of expression
    PREC_COUNT        // size of the table, must stay last
} precIndex;

// [AI] Claude (Anthropic): interface of the expression parser,
// prompt: "Napis precedencnu analyzu podla mojej tabulky, zatial bez AST, a pripoj ju k parseru."
// Parameter out (root of AST) was added by the author.

/**
 * Parses an expression starting with p->current using precedence analysis.
 * After success p->current is the first token after the expression
 * (then, do, EOL, ...), it is not consumed.
 * Returns 0 on success, ERR_SYN on syntax error, or error of scanner.
 */
int parseExpression(parserS *p, astNode **out);

/**
 * Same as parseExpression, but the first operand (ID) was already read
 * by the parser and is given in first (rule <expr_rest>).
 */
int parseExpressionFrom(parserS *p, const tokenS *first, astNode **out);

#endif  // EXPR_PARSER