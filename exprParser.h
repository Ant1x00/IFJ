#ifndef EXPR_PARSER
#define EXPR_PARSER

enum {
    PREC_IDENTIFIER,
    PREC_STRING,

    // Operands
    PREC_MUL,
    PREC_DIV,
    PREC_PLUS,
    PREC_MINUS,

    // Parent
    PREC_LPARENT,
    PREC_RPARENT,

    // Bool
    PREC_GREATER,
    PREC_LESSER,
    PREC_LESSER_EQUEAL,
    PREC_GREATER_EQUEAL,
    PREC_EQUEAL,
    PREC_NOT_EQUEAL,
};

#endif  // EXPR_PARSER