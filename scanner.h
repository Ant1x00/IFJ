/**
 * IFJ 2025/26
 *
 * lexical analyzator
 *
 * @author xantalm00
 */

#ifndef SCANNER_H
#define SCANNER_H
#include "str.h"

// Type of token
typedef enum {
    TOKEN_LPAREN,           // (
    TOKEN_RPAREN,           // )
    TOEKN_LBRACKET,         // [
    TOKEN_RBRACKET,         // ]
    TOKEN_LESS,             // <
    TOKEN_LESS_EQUAL,       // <=
    TOKEN_GREATER,          // >
    TOKEN_GREATER_EQUAL,    // >=
    TOKEN_EQUAL,            // ==
    TOKEN_NOT_EQUAL,        // !=
    TOKEN_ASSIGN,           // =
    TOKEN_SEMICOLONE,       // ;
    TOKEN_COMMA,            // ,
    TOKEN_DOT,              // .
    TOKEN_2DOT,             // :
    TOKEN_PLUS,             // +
    TOKEN_MINUS,            // -
    TOKEN_MUL,              // * 
    TOKEN_DIV,              // /
    TOKEN_LOGIC_AND,        // &
    TOKEN_AND,              // &&
    TOKEN_LOGIC_OR,         // |
    TOKEN_OR,               // ||
    TOKEN_PRINT,            // --- BUILD IN FUNCTIONS ---
    TOKEN_READLINE,         
    TOKEN_READ_INT,            
    TOKEN_READ_DOUBLE,            
    TOKEN_TOSTR,              
    TOKEN_TOINT,           
    TOKEN_STR_LENGTH,        
    TOKEN_SUBSTR,           
    TOKEN_ORD,              
    TOKEN_CHR,              //---------------------------
    TOKEN_IMPORT,           // import
    TOKEN_VAR,              // var
    TOKEN_VAL,              // val
    TOKEN_DO,               // do
    TOKEN_THEN,             // then
    TOKEN_IF,               // if
    TOKEN_ELSE,             // else
    TOKEN_WHILE,            // while
    TOKEN_DEF,              // def
    TOKEN_RETURN,           // return
    TOKEN_MAIN,             // main
    TOKEN_NUM,              // cislo
    TOKEN_DOUBLE_NUM,       // cislo double
    TOKEN_STRING,           // string
    TOKEN_TYPE_INT,         // type Int 
    TOKEN_TYPE_STRING,      // type String
    TOKEN_TYPE_DOUBLE,      // type Double
    TOKEN_UNIT,             // Usnit (DATE TYPE)
    TOKEN_IS,               // is 
    TOKEN_IFJ,              // ifj
    TOKEN_STATIC,           // static
    TOKEN_ID,               // ID
    TOKEN_EOL,              // End of line
    TOKEN_EOF,              // End of file
    TOKEN_ERROR,            // Error 
    TOKEN_INDENT,
    TOKEN_DEDENT
} tokenType;

// Value of token
typedef union {
    char *stringValue;
    int *numValue;
    double *floatValue;
} tokenValue;

// Token structure
typedef struct {
    tokenType type;
    tokenValue value;
    int newLineBefore;
} tokenS;

#define STR_COPY_THRESHOLD 1024

// Switch state
typedef enum {
    STATE_START,
    STATE_MAIN,
    STATE_ID,
    STATE_NUMBER,
    STATE_STRING,
    STATE_KEYWORD,
    STATE_COMMENT_LINE,
    STATE_COMMENT_BLOCK,
    STATE_COMMENT_BLOCK_END,
    STATE_NUMBER_FLOAT,
    STATE_MULTI_STRING,
    STATE_STRING_ESCAPE,
    STATE_NUM_HEX,
    STATE_NUMBER_EXP_START,
    STATE_NUMBER_EXP_SIGN,
    STATE_NUMBER_EXP
} stateS;

// Node of indent
typedef struct indentNode{
    int level;
    struct indentNode *next;
} indentNodeS;

// Indent stack 
typedef struct indentStack{
    indentNodeS *top;
} indentStackS;

/**
 * @brief Load values in to buffer and 
 * get token from the buffer
 * 
 * @param buffer string to load values in 
 * @param token struct for token and value passing
 * @return token type, token value
 */
int getNextToken(string *buffer, tokenS *token);

int scannerInit(void);

void scannerFree(void);
#endif
