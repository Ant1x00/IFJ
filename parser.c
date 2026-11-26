#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "parser.h"
#include "token.h"
#include "scanner.h"
#include "error.h"
#include "exprParser.h"
#include <stdbool.h>

// [AI] Claude (Anthropic): macro that calls a function and returns its error
// code if it failed, prompt: "Prerob mi toto macro"
// Calls a parser function and returns its error code if it failed
#define TRY(call)          \
  do {                     \
    int err_ = (call);     \
    if (err_ != 0)         \
      return err_;         \
  } while (0)

// Function declaration
int parseStmt(parserS *p);
int parseBlock(parserS *p);

static int expect(parserS *p, tokenType type) {
    if (p->current.type != type) {
        return ERR_SYN;
    }
    // [AI] Claude (Anthropic): prompt: "Lexikalna chyba za ocakavanym tokenom sa vracia ako 2 namiesto 1, oprav."
    return advance(p);
}

// Is it type
bool isType(const int type) {
    switch(type) {
        case(TOKEN_TYPE_INT):
        case(TOKEN_TYPE_DOUBLE):
        case(TOKEN_TYPE_STRING):
        case(TOKEN_TYPE_BOOLEAN):
        case(TOKEN_UNIT):
            return true;
        default:
            return false;
    }
}

// [AI] Claude (Anthropic): expression start updated for BOOLTHEN, statement
// start without operators, prompt: "Napis precedencnu analyzu podla mojej
// tabulky, zatial bez AST, a pripoj ju k parseru."
// Token can start an expression
bool isExprStart(const int type) {
    switch(type) {
        case(TOKEN_ID):
        case(TOKEN_NUM):
        case(TOKEN_DOUBLE_NUM):
        case(TOKEN_STRING):
        case(TOKEN_TRUE):
        case(TOKEN_FALSE):
        case(TOKEN_LPAREN):
        case(TOKEN_PLUS):
        case(TOKEN_MINUS):
        case(TOKEN_NOT):
            return true;
        default:
            return false;
    }
}

// Token can start a statement
// (logical line can not start with an operator, specification 1.2)
bool isStmtStart(const int type) {
    switch(type) {
        case(TOKEN_ID):
        case(TOKEN_VAR):
        case(TOKEN_VAL):
        case(TOKEN_IF):
        case(TOKEN_WHILE):
        case(TOKEN_RETURN):
        case(TOKEN_LPAREN):
        case(TOKEN_NUM):
        case(TOKEN_DOUBLE_NUM):
        case(TOKEN_STRING):
        case(TOKEN_TRUE):
        case(TOKEN_FALSE):
            return true;
        default:
            return false;
    }
}

//-------------------------------------------
// [AI] Claude (Anthropic): function call and connection of precedence
// analysis, prompt: "Napis precedencnu analyzu podla mojej tabulky, zatial
// bez AST, a pripoj ju k parseru."

// <expr>: expression parsed by precedence analysis
static int parseExpr(parserS *p) {
  if (!isExprStart(p->current.type))
    return ERR_SYN;
  astNode *tmp = NULL;
  return parseExpression(p, &tmp);
}

// Term (literal, ID or unit literal ()), argument of a call in basic version
static int parseTerm(parserS *p) {
  switch (p->current.type) {
  case TOKEN_ID:
  case TOKEN_NUM:
  case TOKEN_DOUBLE_NUM:
  case TOKEN_STRING:
  case TOKEN_TRUE:
  case TOKEN_FALSE:
    return advance(p);
  case TOKEN_LPAREN:
    // Unit literal ()
    TRY(advance(p));
    return expect(p, TOKEN_RPAREN);
  default:
    return ERR_SYN;
  }
}

// Arguments of a call, '(' was already read, ends after ')'
// args: term {, term} with optional trailing comma before new line
static int parseCallArgs(parserS *p) {
  if (p->current.type == TOKEN_RPAREN)
    return advance(p);
  while (1) {
    TRY(parseTerm(p));
    if (p->current.type == TOKEN_RPAREN)
      return advance(p);
    TRY(expect(p, TOKEN_COMMA));
    // Trailing comma is allowed only with a new line before ')'
    if (p->current.type == TOKEN_RPAREN)
      return p->current.newLineBefore ? advance(p) : ERR_SYN;
  }
}

// <term_or_calling>: function call or expression
static int parseTermOrCalling(parserS *p) {
  if (p->current.type == TOKEN_ID) {
    TRY(advance(p));
    // ID ( ... ) is a function call
    if (p->current.type == TOKEN_LPAREN) {
      TRY(advance(p));
      return parseCallArgs(p);
    }
    // Otherwise expression starting with already read ID
    astNode *tmp = NULL;
    return parseExpressionFrom(p, &p->previous, &tmp);
  }
  return parseExpr(p);
}
//------------------------------------

// <ret_expr>
int parseRetExpr(parserS *p) {
  if (isExprStart(p->current.type))
    return parseTermOrCalling(p);
  if (p->current.type == TOKEN_SEMICOLONE ||
      p->current.type == TOKEN_EOL ||
      p->current.type == TOKEN_DEDENT)
    return 0;                         
  return ERR_SYN;
}

// Check prolog
int parseProlog(parserS *p) {
    TRY(expect(p, TOKEN_IMPORT));

    // Prolog must be exactly "ifj26"
    if (p->current.type != TOKEN_ID || strcmp(p->current.stringValue, "ifj26") != 0)
        return ERR_SYN;
    TRY(advance(p));
    TRY(expect(p, TOKEN_DOT));
    TRY(expect(p, TOKEN_MUL));
    TRY(expect(p, TOKEN_EOL));
    return 0;
}

// EOl after main or def
int parseMainEol(parserS *p) {
    if(p->current.type == TOKEN_EOL)
        return advance(p);
    if(p->current.type == TOKEN_DEF)
        return 0;
    return ERR_SYN;
}

// Check for main
int parseMain(parserS *p, bool *isMain) {
    if(p->current.type == TOKEN_MAIN) {
        *isMain = true;
        TRY(advance(p));
        return parseMainEol(p); 
    } 
    if(p->current.type == TOKEN_DEF) {
        *isMain = false;
        return 0;
    }
    return ERR_SYN;
}

// Check param and it's type
int parseParam(parserS *p) {
    TRY(expect(p, TOKEN_ID));
    TRY(expect(p, TOKEN_2DOT));
    if(isType(p->current.type) == false)
        return ERR_SYN;
    return advance(p);
}

// Check through all parametrs  
int parseParamRest(parserS *p) {
    if(p->current.type == TOKEN_COMMA) {
        TRY(advance(p));            // consume ','
        // [AI] Claude (Anthropic): prompt: "Povol koncovu ciarku, len ak je pred zatvorkou novy riadok."
        // Trailing comma is allowed only with a new line before ')'
        if(p->current.type == TOKEN_RPAREN)
            return p->current.newLineBefore ? 0 : ERR_SYN;
        TRY(parseParam(p));
        return parseParamRest(p);
    }
    if(p->current.type == TOKEN_RPAREN)
        return 0;
    return ERR_SYN;
}

// Check all parametrs 
int parseParams(parserS *p) {
    if(p->current.type == TOKEN_ID) {
        TRY(parseParam(p));
        return parseParamRest(p);
    }
    if(p->current.type == TOKEN_RPAREN)
        return 0;
    return ERR_SYN;
}

// Check return value
int parseRetVal(parserS *p) {
    if(p->current.type == TOKEN_2DOT) {
        TRY(advance(p));
        if(isType(p->current.type) == false)
            return ERR_SYN;
        return advance(p);
    }
    if(p->current.type == TOKEN_ASSIGN) 
        return 0;
    return ERR_SYN;
}

// <stmts_else> -> EOL | ; | eps
int parseStmtsElse(parserS *p) {
    if(isStmtStart(p->current.type)) return parseStmt(p);
    if(p->current.type == TOKEN_DEDENT)
        return 0;
    return ERR_SYN;
}

// <stmts> -> ; | EOL | eps
int parseStmts(parserS *p) {
    if((p->current.type == TOKEN_SEMICOLONE) ||
        (p->current.type == TOKEN_EOL)) {
        TRY(advance(p));
        return parseStmtsElse(p);
    }
    if(p->current.type == TOKEN_DEDENT)
        return 0;
    return ERR_SYN;   
}

// <id_stmt> -> = <term_or_calling> | ( <args> ) | <expr_rest>
// [AI] Claude (Anthropic) added call statement and precedence analysis,
// prompt: "Napis precedencnu analyzu podla mojej tabulky, zatial bez AST, a pripoj ju k parseru."
int parseIdStmt(parserS *p) {
    if(p->current.type == TOKEN_ASSIGN) {
        TRY(advance(p));
        return parseTermOrCalling(p);
    }
    // Call statement ID ( args )
    if(p->current.type == TOKEN_LPAREN) {
        TRY(advance(p));
        return parseCallArgs(p);
    }
    // Expression whose first ID was already read
    astNode *tmp = NULL;
    return parseExpressionFrom(p, &p->previous, &tmp);
}

// <var>
int parseVar(parserS *p) {
    TRY(expect(p, TOKEN_VAR));
    TRY(expect(p, TOKEN_ID));
    TRY(parseRetVal(p));
    TRY(expect(p, TOKEN_ASSIGN));
    return parseTermOrCalling(p);
}

// <val>
int parseVal(parserS *p) {
    TRY(expect(p, TOKEN_VAL));
    TRY(expect(p, TOKEN_ID));
    TRY(parseRetVal(p));
    TRY(expect(p, TOKEN_ASSIGN));
    return parseTermOrCalling(p);
}

// <return>
int parseReturn(parserS *p) {
    TRY(expect(p, TOKEN_RETURN));
    return parseRetExpr(p);
}

// <if>
int parseIf(parserS *p) {
    TRY(expect(p, TOKEN_IF));
    TRY(parseExpr(p));
    TRY(expect(p, TOKEN_THEN));
    TRY(parseBlock(p));
    TRY(expect(p, TOKEN_ELSE));
    return parseBlock(p);
}

// <while>
int parseWhile(parserS *p) {
    TRY(expect(p, TOKEN_WHILE));
    TRY(parseExpr(p));
    TRY(expect(p, TOKEN_DO));
    return parseBlock(p);
}

// <stmt>
// [AI-assisted] Author's function, Claude (Anthropic) fixed token consuming
// and added the expression branch, prompt: "Skontroluj mi kod."
int parseStmt(parserS *p) {
    switch(p->current.type) {
        case(TOKEN_ID):
            TRY(advance(p));
            TRY(parseIdStmt(p));    
            return parseStmts(p);
        case(TOKEN_VAR):
            TRY(parseVar(p));
            return parseStmts(p);
        case(TOKEN_VAL):
            TRY(parseVal(p));
            return parseStmts(p);
        case(TOKEN_RETURN):
            TRY(parseReturn(p));
            return parseStmts(p);
        case(TOKEN_IF):
            TRY(parseIf(p));
            return parseStmtsElse(p);
        case(TOKEN_WHILE):
            TRY(parseWhile(p));
            return parseStmtsElse(p);
        default:
            // Expression statement, it can not start with an operator
            if (isStmtStart(p->current.type)) {
                TRY(parseExpr(p));
                return parseStmts(p);
            }
            return ERR_SYN;
    }
}

// <block>
int parseBlock(parserS *p) {
    TRY(expect(p, TOKEN_EOL));
    TRY(expect(p, TOKEN_INDENT));
    TRY(parseStmt(p));
    return expect(p, TOKEN_DEDENT);;
}

// <body>
int parseBody(parserS *p) {
    if (p->current.type == TOKEN_EOL)
        return parseBlock(p);
    if (isExprStart(p->current.type)) {   // one-line body
        TRY(parseTermOrCalling(p));
        return expect(p, TOKEN_EOL);
    }
    return ERR_SYN;
}

// <function> 
int parseFunction(parserS *p) {
    bool isMain;
    TRY(parseMain(p, &isMain));
    TRY(expect(p, TOKEN_DEF));
    TRY(expect(p, TOKEN_ID));
    TRY(expect(p, TOKEN_LPAREN));
    TRY(parseParams(p));
    TRY(expect(p, TOKEN_RPAREN));
    TRY(parseRetVal(p));                  
    TRY(expect(p, TOKEN_ASSIGN));
    return parseBody(p);
}

// <functions>
int parseFunctions(parserS *p) {
    if (p->current.type == TOKEN_MAIN || p->current.type == TOKEN_DEF) {
        TRY(parseFunction(p));
        return parseFunctions(p);
    }
    if (p->current.type == TOKEN_EOF)
        return 0;                           
    return ERR_SYN;
}

int parse(void) {
    parserS parser;
    parser.current.stringValue = NULL;
    parser.previous.stringValue = NULL;
    if(strInit(&parser.buffer) != 0)
        return ERR_INTERNAL;

    int result = advance(&parser);
    if(result == 0)
        result = parseProlog(&parser);
    if(result == 0)
        result = parseFunctions(&parser);
    if(result == 0)
        result = expect(&parser, TOKEN_EOF);

    free(parser.current.stringValue);
    free(parser.previous.stringValue);
    strFree(&parser.buffer);
    return result;
}