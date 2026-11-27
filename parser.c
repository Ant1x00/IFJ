/**
 * IFJ 2026/27
 *
 * Syntax analysis by recursive descent (LL grammar), building of AST.
 *
 * @author xadamo04
 * @author xantalm00
 *
 * Recursive descent and building of AST for statements, blocks, functions
 * and program were written by the xadamo04. Parts written or changed by AI
 * are marked with [AI] / [AI-assisted] comments.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "parser.h"
#include "token.h"
#include "scanner.h"
#include "error.h"
#include "exprParser.h"
#include <stdbool.h>
#include "ast.h"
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
int parseStmt(parserS *p, astNode **out);
int parseBlock(parserS *p, astNode **out);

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
// Converts token of type (Int, Double, ...) to valType
static valType tokenToValType(tokenType type) {
    switch (type) {
        case TOKEN_TYPE_INT:
            return TYPE_INT;
        case TOKEN_TYPE_DOUBLE:
            return TYPE_DOUBLE;
        case TOKEN_TYPE_STRING:
            return TYPE_STRING;
        case TOKEN_TYPE_BOOLEAN:
            return TYPE_BOOL;
        case TOKEN_UNIT:
            return TYPE_UNIT;
        default:
            return TYPE_UNKNOWN;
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
// Building of AST in these functions (out parameters, leaves of terms,
// AST_CALL node with list of arguments) was written by the author, not by AI.
//
// <expr>: expression parsed by precedence analysis
static int parseExpr(parserS *p, astNode **out) {
  if (!isExprStart(p->current.type))
    return ERR_SYN;
  return parseExpression(p, out);
}

// Term (literal, ID or unit literal ()), argument of a call in basic version
static int parseTerm(parserS *p,astNode **out) {
  switch (p->current.type) {
  case TOKEN_ID:
  case TOKEN_NUM:
  case TOKEN_DOUBLE_NUM:
  case TOKEN_STRING:
  case TOKEN_TRUE:
  case TOKEN_FALSE:{
    astNode *leaf = NULL;
    if (p->current.type == TOKEN_ID)
    leaf = astNew(AST_ID, p->current.stringValue);
    else{
    leaf = astNew(AST_LITERAL, p->current.stringValue);
    }
    if (leaf == NULL)
        return ERR_INTERNAL;
    if (p->current.type != TOKEN_ID)
        leaf->op = p->current.type;
    *out = leaf;
    return advance(p);
  }
  case TOKEN_LPAREN:{
    // Unit literal ()
    astNode *unitNode = astNew(AST_LITERAL, NULL);
    if (unitNode == NULL)
        return ERR_INTERNAL;
    unitNode->op = TOKEN_UNIT;
    *out = unitNode;
    TRY(advance(p));
    return expect(p, TOKEN_RPAREN);
  }default:
    return ERR_SYN;
  }
}

// Arguments of a call, '(' was already read, ends after ')'
// args: term {, term} with optional trailing comma before new line
static int parseCallArgs(parserS *p, astNode *call) {
  if (p->current.type == TOKEN_RPAREN)
    return advance(p);
  while (1) {
    astNode *arg = NULL;
    TRY(parseTerm(p, &arg));
    astAppend(&call->left, arg);
    if (p->current.type == TOKEN_RPAREN)
      return advance(p);
    TRY(expect(p, TOKEN_COMMA));
    // Trailing comma is allowed only with a new line before ')'
    if (p->current.type == TOKEN_RPAREN)
      return p->current.newLineBefore ? advance(p) : ERR_SYN;
  }
}

// <term_or_calling>: function call or expression
static int parseTermOrCalling(parserS *p, astNode **out) {
  if (p->current.type == TOKEN_ID) {
    TRY(advance(p));
    // ID ( ... ) is a function call
    if (p->current.type == TOKEN_LPAREN) {
      astNode *call = astNew(AST_CALL, p->previous.stringValue);
      if (call == NULL)
          return ERR_INTERNAL;
      TRY(advance(p));
      TRY(parseCallArgs(p, call));
      *out = call;
      return 0;
    }

    // Otherwise expression starting with already read ID

    return parseExpressionFrom(p, &p->previous, out);
  }
  return parseExpr(p, out);
}
//------------------------------------

// <ret_expr>
int parseRetExpr(parserS *p, astNode **out) {
  if (isExprStart(p->current.type)){
    return parseTermOrCalling(p, out);
  }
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
int parseParam(parserS *p, astNode **out) {
    TRY(expect(p, TOKEN_ID));
    astNode *node = astNew(AST_PARAM, p->previous.stringValue);
    if (node == NULL)
        return ERR_INTERNAL;
    TRY(expect(p, TOKEN_2DOT));
    if(isType(p->current.type) == false)
        return ERR_SYN;
    node->declType = tokenToValType(p->current.type);
    *out = node;
    return advance(p);
}

// Check through all parametrs  
int parseParamRest(parserS *p, astNode **out) {
    if(p->current.type == TOKEN_COMMA) {
        TRY(advance(p));            // consume ','
        // [AI] Claude (Anthropic): prompt: "Povol koncovu ciarku, len ak je pred zatvorkou novy riadok."
        // Trailing comma is allowed only with a new line before ')'
        if(p->current.type == TOKEN_RPAREN)
            return p->current.newLineBefore ? 0 : ERR_SYN;
        TRY(parseParam(p, out));
        return parseParamRest(p, &(*out)->next);
    }
    if(p->current.type == TOKEN_RPAREN)
        return 0;
    return ERR_SYN;
}

// Check all parametrs 
int parseParams(parserS *p, astNode **out) {
    if(p->current.type == TOKEN_ID) {
        TRY(parseParam(p, out));
        return parseParamRest(p, &(*out)->next);
    }
    if(p->current.type == TOKEN_RPAREN)
        return 0;
    return ERR_SYN;
}

// Check return value
int parseRetVal(parserS *p , valType *type) {
    if(p->current.type == TOKEN_2DOT) {
        TRY(advance(p));
        if(isType(p->current.type) == false)
            return ERR_SYN;
        *type = tokenToValType(p->current.type);
        return advance(p);
    }
    if(p->current.type == TOKEN_ASSIGN){
        *type = TYPE_UNKNOWN;
        return 0;
    }
    return ERR_SYN;
}

// <stmts_else> -> EOL | ; | eps
int parseStmtsElse(parserS *p, astNode **out) {
    if(isStmtStart(p->current.type)) return parseStmt(p, out);
    if(p->current.type == TOKEN_DEDENT)
        return 0;
    return ERR_SYN;
}

// <stmts> -> ; | EOL | eps
int parseStmts(parserS *p, astNode **out) {
    if((p->current.type == TOKEN_SEMICOLONE) ||
        (p->current.type == TOKEN_EOL)) {
        TRY(advance(p));
        return parseStmtsElse(p, out);
    }
    if(p->current.type == TOKEN_DEDENT)
        return 0;
    return ERR_SYN;   
}

// <id_stmt> -> = <term_or_calling> | ( <args> ) | <expr_rest>
// [AI] Claude (Anthropic) added call statement and precedence analysis,
// prompt: "Napis precedencnu analyzu podla mojej tabulky, zatial bez AST, a pripoj ju k parseru."
// AST nodes (AST_ASSIGN, AST_CALL) and out parameter were added by the author.
int parseIdStmt(parserS *p, astNode **out) {
    if(p->current.type == TOKEN_ASSIGN) {
        astNode *node = astNew(AST_ASSIGN, p->previous.stringValue);
        if (node == NULL)
            return ERR_INTERNAL;
        TRY(advance(p));

        TRY(parseTermOrCalling(p, &node->left));
        *out = node;
        return 0;
    }
    // Call statement ID ( args )
    if(p->current.type == TOKEN_LPAREN) {
        astNode *call = astNew(AST_CALL, p->previous.stringValue);
        if (call == NULL)
            return ERR_INTERNAL;
        TRY(advance(p));
        TRY(parseCallArgs(p, call));
        *out = call;
        return 0;
    }
    // Expression whose first ID was already read
    return parseExpressionFrom(p, &p->previous, out);
}

// <var>
int parseVar(parserS *p, astNode **out) {
    TRY(expect(p, TOKEN_VAR));
    TRY(expect(p, TOKEN_ID));
    astNode *node = astNew(AST_VAR, p->previous.stringValue);
    if (node == NULL)
        return ERR_INTERNAL;
    TRY(parseRetVal(p, &node->declType));
    TRY(expect(p, TOKEN_ASSIGN));
    TRY(parseTermOrCalling(p, &node->left));
    *out = node;
    return 0;
}

// <val>
int parseVal(parserS *p,astNode **out) {
    TRY(expect(p, TOKEN_VAL));
    TRY(expect(p, TOKEN_ID));
    astNode *node = astNew(AST_VAL, p->previous.stringValue);
    if (node == NULL)
        return ERR_INTERNAL;
    TRY(parseRetVal(p, &node->declType));
    TRY(expect(p, TOKEN_ASSIGN));
    TRY(parseTermOrCalling(p, &node->left));
    *out = node;
    return 0;

}

// <return>
int parseReturn(parserS *p, astNode **out) {
    TRY(expect(p, TOKEN_RETURN));
    astNode *node = astNew(AST_RETURN, NULL);
    if (node == NULL)
        return ERR_INTERNAL;
    TRY(parseRetExpr(p, &node->left));
    *out = node;
    return 0;
}

// <if>
int parseIf(parserS *p, astNode **out) {
    TRY(expect(p, TOKEN_IF));
    astNode *node = astNew(AST_IF, NULL);
    if (node == NULL)
        return ERR_INTERNAL;
    TRY(parseExpr(p, &node->left));
    TRY(expect(p, TOKEN_THEN));
    TRY(parseBlock(p, &node->right));
    if(p->current.type == TOKEN_ELSE) {
        TRY(advance(p));
        if (p->current.type == TOKEN_IF){
            astNode *elseIfNode = astNew(AST_BLOCK, NULL);
            if(elseIfNode == NULL)
                return ERR_INTERNAL;
            TRY(parseIf(p, &elseIfNode->left));
            node->third = elseIfNode;
        }
        else{
            TRY(parseBlock(p, &node->third));
        }
    }
    *out = node;
    return 0;
}

// <while>
int parseWhile(parserS *p, astNode **out) {
    TRY(expect(p, TOKEN_WHILE));
    astNode *node = astNew(AST_WHILE, NULL);
    if (node == NULL)
        return ERR_INTERNAL;
    TRY(parseExpr(p, &node->left));
    TRY(expect(p, TOKEN_DO));
    TRY(parseBlock(p, &node->right));
    *out = node;
    return 0;
}

// <stmt>
// [AI-assisted] Author's function, Claude (Anthropic) fixed token consuming
// and added the expression branch, prompt: "Skontroluj mi kod."
// Chaining of statements into AST list (next) was written by the author.
int parseStmt(parserS *p, astNode **out) {
    switch(p->current.type) {
        case(TOKEN_ID):
            TRY(advance(p));
            TRY(parseIdStmt(p, out));
            return parseStmts(p,&(*out)->next);
        case(TOKEN_VAR):
            TRY(parseVar(p, out));
            return parseStmts(p,&(*out)->next);
        case(TOKEN_VAL):
            TRY(parseVal(p, out));
            return parseStmts(p,&(*out)->next);
        case(TOKEN_RETURN):
            TRY(parseReturn(p, out));
            return parseStmts(p,&(*out)->next);
        case(TOKEN_IF):{
            TRY(parseIf(p, out));
            return parseStmtsElse(p,&(*out)->next);
        }
        case(TOKEN_WHILE):{
            TRY(parseWhile(p, out));
            return parseStmtsElse(p,&(*out)->next);
        }
        default:
            // Expression statement, it can not start with an operator
            if (isStmtStart(p->current.type)) {
                TRY(parseExpr(p, out));
                return parseStmts(p,&(*out)->next);
            }
            return ERR_SYN;
    }
}

// <block>
int parseBlock(parserS *p, astNode **out) {
    TRY(expect(p, TOKEN_EOL));
    TRY(expect(p, TOKEN_INDENT));
    astNode *node =astNew(AST_BLOCK, NULL);
    if (node == NULL)
        return ERR_INTERNAL;
    TRY(parseStmt(p, &node->left));
    TRY(expect(p, TOKEN_DEDENT));
    *out = node;
    return 0;
}

// <body>
int parseBody(parserS *p, astNode **out) {
    if (p->current.type == TOKEN_EOL){
        return parseBlock(p, out);
    }
    if (isExprStart(p->current.type)) {   // one-line body
        TRY(parseTermOrCalling(p, out));
        return expect(p, TOKEN_EOL);
    }
    return ERR_SYN;
}

// <function> 
int parseFunction(parserS *p, astNode **out) {
    bool isMain;
    TRY(parseMain(p, &isMain));
    TRY(expect(p, TOKEN_DEF));
    TRY(expect(p, TOKEN_ID));
    astNode *root = astNew(AST_FUNC, p->previous.stringValue);
    if (root == NULL)
        return ERR_INTERNAL;
    root->isMain = isMain;
    TRY(expect(p, TOKEN_LPAREN));
    TRY(parseParams(p, &root->left));
    TRY(expect(p, TOKEN_RPAREN));
    TRY(parseRetVal(p , &root->declType));
    TRY(expect(p, TOKEN_ASSIGN));
    TRY(parseBody(p, &root->right));
    *out = root;
    return 0;
}

// <functions>
int parseFunctions(parserS *p, astNode **out) {
    if (p->current.type == TOKEN_MAIN || p->current.type == TOKEN_DEF) {
        TRY(parseFunction(p, out));
        return parseFunctions(p, &(*out)->next);
    }
    if (p->current.type == TOKEN_EOF)
        return 0;                           
    return ERR_SYN;
}

int parse(astNode **program) {
    parserS parser;
    parser.current.stringValue = NULL;
    parser.previous.stringValue = NULL;
    astNode *root = astNew(AST_PROGRAM, NULL);
    if (root == NULL)
        return ERR_INTERNAL;
    if(strInit(&parser.buffer) != 0)
        return ERR_INTERNAL;
    int result = advance(&parser);
    if(result == 0)
        result = parseProlog(&parser);
    if(result == 0)
        result = parseFunctions(&parser, &root->left);
    if(result == 0)
        result = expect(&parser, TOKEN_EOF);
    free(parser.current.stringValue);
    free(parser.previous.stringValue);
    strFree(&parser.buffer);
    *program = root;
    return result;
}