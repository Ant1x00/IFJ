/**
 * Implementace překladače imperativního jazyka IFJ26
 * IFJ 2026/27
 *
 * Generating tokens for parser.
 *
 * @author xantalm00 <Jméno Příjmení>
 */
#include "scanner.h"
#include "error.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

#define NO_PUSHBACK -2
#define LINE_CONTINUE -1 

// Structure of scanner 
static struct  {
  indentStackS *indents;  
  int parenDepth;
  int pendingDedents;
  int atLineStart;
  int lastWasEol;
  int eofReached;
  int pushback;
} scanner;

// [AI] Claude (Anthropic): readChar + pushback, prompt: "Vyries mi vracanie znaku na vstup."
// Reads next char from stdin
// Returns pushback char if stored, otherwise next char from stdin
static int readChar(void) {
  if (scanner.pushback != NO_PUSHBACK) {
    int c = scanner.pushback;
    scanner.pushback = NO_PUSHBACK;
    return c;
  }
  return getc(stdin);
}

// Push new indent level
static int indentStackPush(indentStackS *s, int indent) {
  indentNodeS* value = (indentNodeS*)malloc(sizeof(indentNodeS));
  if(value == NULL) return ERR_INTERNAL;

  value->level = indent;
  value->next = s->top;
  s->top = value;
  return 0;
}

// Create indent stack with base level 0
static indentStackS* indentStackInit(void) {
  indentStackS *s = (indentStackS*)malloc(sizeof(indentStackS)); 
  if (s == NULL) return NULL;

  s->top = NULL;
  if (indentStackPush(s, 0) !=0) {  
    free(s);
    return NULL;
  }
  return s;
}

// Free indent stack
static void indentFreeStack(indentStackS *s) {
  if (s == NULL)
    return;

  while(s->top != NULL) {
      indentNodeS* remove = s->top;
      s->top = remove->next;
      free(remove); 
  }
  free(s);
}

// Remove top level (level 0 stays)
static void indentStackPop(indentStackS *s) {
  if (s->top == NULL) return;
  if (s->top->level == 0) return;

  indentNodeS *remove = s->top;
  s->top = remove->next;
  free(remove);
}

// Returns curretnt indent level
static int indentStackTop(indentStackS *s) {
  return s->top->level;
}

// [AI] Claude (Anthropic): skipping of a (nested) block comment at line start,
// prompt: "Oprav, aby riadok obsahujuci iba blokovy komentar negeneroval EOL navyse."
// Skips a block comment whose opening was already read,
// sets *hadNewline if the comment contains a new line
static int skipBlockComment(int *hadNewline) {
  int depth = 1;
  int c, next;
  *hadNewline = 0;
  while (depth > 0) {
    c = readChar();
    if (c == EOF)
      return ERR_LEX;
    if (c == '\n') {
      *hadNewline = 1;
    } else if (c == '*') {
      next = readChar();
      if (next == '/')
        depth--;
      else
        ungetc(next, stdin);
    } else if (c == '/') {
      next = readChar();
      if (next == '*')
        depth++;
      else
        ungetc(next, stdin);
    }
  }
  return 0;
}

// [AI-assisted] Author's function, Claude (Anthropic) fixed the space counting
// loop and added skipping of comment-only lines, prompt: code review + "Chyba mi nejake osetrenie?"
// [AI] Claude (Anthropic) added skipping of lines with only block comments,
// prompt: "Oprav, aby riadok obsahujuci iba blokovy komentar negeneroval EOL navyse."
static int handleLineStart(tokenS *token) {
  int c;
  int count;
  // Count of white spaces
  while(1) {
    count = 0;
    c = readChar();

    while (c == ' ' || c == '\r') {
      if (c == ' ')
        count++;
      c = readChar();
    }

    // Skip block comments without new line (they act as a white space)
    int lineDone = 0;
    while (c == '/') {
      int next = readChar();
      if (next == '/') {
        // Line comment, skip the rest of the line
        do {
          c = readChar();
        } while (c != '\n' && c != EOF);
        lineDone = 1;
        break;
      }
      if (next != '*') {
        // Not a block comment, return both characters to input
        ungetc(next, stdin);
        scanner.pushback = c;
        c = '/';
        break;
      }
      int hadNewline;
      int err = skipBlockComment(&hadNewline);
      if (err != 0)
        return err;
      c = readChar();
      while (c == ' ' || c == '\t' || c == '\r')
        c = readChar();
      if (hadNewline) {
        // Multi-line comment behaves as EOL, only a line comment may follow
        if (c == '/') {
          next = readChar();
          if (next != '/')
            return ERR_LEX;
          do {
            c = readChar();
          } while (c != '\n' && c != EOF);
        }
        if (c != '\n' && c != EOF)
          return ERR_LEX;
        lineDone = 1;
        break;
      }
    }
    if (lineDone) {
      if (c == '\n')
        continue;
      scanner.eofReached = 1;
      count = 0;
      break;
    }
    // Pushback holds '/', a content of the line starts here
    if (scanner.pushback != NO_PUSHBACK) {
      c = EOF; // Chars are returned, ungetc after loop does nothing
      break;
    }

    // End of file handleing
    if(c == EOF) {
      scanner.eofReached = 1;
      count = 0;
      break;
    }

    // Skip tabs 
    if(c == '\t') { 
      while(1) {
        c = readChar();
        if((c == ' ') || (c == '\t') || (c == '\r'))
          continue;
        if(c == '\n') {
          break;
        }
        if(c == EOF) {
          scanner.eofReached = 1;
          count = 0;
          break;
        } 
        return ERR_LEX;
      }
    }

    // Skip empty lines
    if(c == '\n') {
      continue;
    } else {
      break;
    } 
  }
  
  // Return character to stream
  ungetc(c, stdin);
  scanner.atLineStart = 0;

  int top = indentStackTop(scanner.indents);

  // Same amount nothing changes
  if(top == count) {
    return LINE_CONTINUE;
  }

  // More spaces return indent
  if(count > top) {
    if(indentStackPush(scanner.indents, count) != 0)
      return ERR_INTERNAL;
    token->type = TOKEN_INDENT;
    return 0;
  }
  // Smaller indent, close blocks
  int dedentCount = 0;  
  while(indentStackTop(scanner.indents) > count) {
    indentStackPop(scanner.indents);
    dedentCount++;
  }
  // Level does exist on stack
  if(indentStackTop(scanner.indents) != count)
    return ERR_LEX;

  scanner.pendingDedents = dedentCount - 1;
  token->type = TOKEN_DEDENT;
  return 0;
}

// Initiate scanner
int scannerInit(void) {
  scanner.indents = indentStackInit();
  if (scanner.indents == NULL) return ERR_INTERNAL;
  scanner.parenDepth = 0;
  scanner.pendingDedents = 0;
  scanner.atLineStart = 1;
  scanner.lastWasEol = 1;
  scanner.eofReached = 0;
  scanner.pushback = NO_PUSHBACK;
  return 0;
}

// Free scanner
void scannerFree(void) {
  indentFreeStack(scanner.indents);
  scanner.indents = NULL;
}

// Lexical analyzer generating new token
int getNextToken(string *buffer, tokenS *token) {
  FILE *source = stdin;
  stateS state = STATE_START;
  token->type = TOKEN_ERROR;
  token->stringValue = NULL;
  token->newLineBefore = 0;

  // Buffer must be empty for every new token
  strClear(buffer);

  int c;                  // Load getc in to c 
  int depth = 0;          // Depth of nested block comments
  int commentNewline = 0; // Block comment contains new line
  int leadingZero = 0;    // Int literal starts with 0
  int next, next2;        // Look ahead 
  
  // Return dedent
  if(scanner.pendingDedents > 0) {
    scanner.pendingDedents--;
    token->type = TOKEN_DEDENT;
    return 0;
  }

  // EOF reached 
  if(scanner.eofReached == 1) {
    token->type = TOKEN_EOF;
    return 0;
  }

  // Check for a new line
  if (scanner.atLineStart == 1 && scanner.parenDepth == 0) {
    int result = handleLineStart(token);
    if (result != LINE_CONTINUE)
      return result;
  }

  // Check for end of flie
  if (scanner.eofReached == 1) {
    token->type = TOKEN_EOF;
    return 0;
  }

  scanner.lastWasEol = 0;

  // Main FSM
  while (1) {
    c = readChar();

    switch (state) {
    // Start
    case STATE_START:
      // White space skip
      if (c == ' ' || c == '\t' || c == '\r')
        continue;

      // New line
      if (c == '\n') {
        if (scanner.parenDepth > 0) {
          // [AI] Claude (Anthropic): prompt: "Povol koncovu ciarku, len ak je pred zatvorkou novy riadok."
          token->newLineBefore = 1;
          continue;
        }
        token->type = TOKEN_EOL;
        scanner.atLineStart = 1;
        scanner.lastWasEol = 1;
        return 0;
      }

      // Comma
      if (c == ',') {
        token->type = TOKEN_COMMA;
        return 0;
      }

      // Semicolone
      if (c == ';') {
        token->type = TOKEN_SEMICOLONE;
        return 0;
      }

      // Colon
      if (c == ':') {
        token->type = TOKEN_2DOT;
        return 0;
      }

      // Lparen
      if (c == '(') {
        scanner.parenDepth++;
        token->type = TOKEN_LPAREN;
        return 0;
      }

      // Rparen
      if (c == ')') {
        if(scanner.parenDepth > 0)
          scanner.parenDepth--;
        token->type = TOKEN_RPAREN;
        return 0;
      }

      // Relational operators
      if (c == '<') {
        next = readChar();
        if (next == '=') {
          token->type = TOKEN_LESS_EQUAL;
        } else {
          ungetc(next, source);
          token->type = TOKEN_LESS;
        }
        return 0;
      }
      if (c == '>') {
        next = readChar();
        if (next == '=') {
          token->type = TOKEN_GREATER_EQUAL;
        } else {
          ungetc(next, source);
          token->type = TOKEN_GREATER;
        }
        return 0;
      }

      // [AI] Claude (Anthropic): operators !, && and || for BOOLTHEN,
      // prompt: "Dopln lexer pre BOOLTHEN podla specifikacie (!, &&, ||, true, false, Boolean)."
      // != or negation !
      if (c == '!') {
        next = readChar();
        if (next == '=') {
          token->type = TOKEN_NOT_EQUAL;
          return 0;
        }
        ungetc(next, source);
        token->type = TOKEN_NOT;
        return 0;
      }

      // Logical and &&, single & is not in IFJ26
      if (c == '&') {
        next = readChar();
        if (next == '&') {
          token->type = TOKEN_AND;
          return 0;
        }
        return ERR_LEX;
      }

      // Logical or ||, single | is not in IFJ26
      if (c == '|') {
        next = readChar();
        if (next == '|') {
          token->type = TOKEN_OR;
          return 0;
        }
        return ERR_LEX;
      }

      // Arithmetics
      if (c == '+') {
        token->type = TOKEN_PLUS;
        return 0;
      }
      if (c == '-') {
        token->type = TOKEN_MINUS;
        return 0;
      }
      if (c == '*') {
        token->type = TOKEN_MUL;
        return 0;
      }

      if (c == '=') {
        next = readChar();
        if (next == '=') {
          token->type = TOKEN_EQUAL;
        } else {
          ungetc(next, source);
          token->type = TOKEN_ASSIGN;
        }
        return 0;
      }

      // Comments
      if (c == '/') {
        next = readChar();
        if (next == '/') {
          state = STATE_COMMENT_LINE;
          continue;
        } else if (next == '*') {
          state = STATE_COMMENT_BLOCK;
          depth = 1;
          commentNewline = 0;
          continue;
        } else {
          ungetc(next, source);
          token->type = TOKEN_DIV;
          return 0;
        }
      }

      // @main
      if (c == '@') {
        state = STATE_MAIN;
        continue;
      }

      // Strings
      if (c == '"') {
        next = readChar();
        if (next == '"') {
          next2 = readChar();
          if (next2 == '"') {
            state = STATE_MULTI_STRING;
            continue;
          }
          // Empty string ""
          ungetc(next2, source);
          token->type = TOKEN_STRING;
          token->stringValue = strGetStr(buffer);
          return 0;
        }
        ungetc(next, source);
        state = STATE_STRING;
        continue;
      }

      // Double starting with dot
      if (c == '.') {
        next = readChar();
        if (isdigit(next)) {
          strAddChar(buffer, c);
          strAddChar(buffer, next);
          state = STATE_NUMBER_DOUBLE;
          continue;
        }
        ungetc(next, source);
        token->type = TOKEN_DOT;
        return 0;
      }

      // Numbers
      if (isdigit(c)) {
        if (c == '0')
          leadingZero = 1;
        strAddChar(buffer, c);
        state = STATE_NUMBER;
        continue;
      }

      // Identifiers start with letter or underscore
      if (isalpha(c) || c == '_') {
        strAddChar(buffer, c);
        state = STATE_ID;
        continue;
      }

      // EOF token
      if (c == EOF) {
        // [AI] Claude (Anthropic): unclosed paren at EOF ends the input,
        // otherwise EOL would be returned forever,
        // prompt: code review + "Oprav mi EOl"
        if (scanner.parenDepth > 0) {
          scanner.eofReached = 1;
          token->type = TOKEN_EOF;
          return 0;
        }
        if(scanner.lastWasEol == 0) {
          scanner.atLineStart = 1;
          token->type = TOKEN_EOL;
          return 0;
        }
        token->type = TOKEN_EOF;
        return 0;
      }

      // Unknown char is lex error
      return ERR_LEX;

    // @main
    case STATE_MAIN:
      // [AI] Claude (Anthropic): isalnum so that e.g. @main1 is a lex error,
      // prompt: code review + "Uprav @main"
      if (isalnum(c) || c == '_') {
        strAddChar(buffer, c);
      } else {
        ungetc(c, source);
        if (strCmpStr(buffer, "main") == 0) {
          token->type = TOKEN_MAIN;
          return 0;
        }
        return ERR_LEX;
      }
      break;

    // Making id
    case STATE_ID:
      if (isalnum(c) || c == '_') {
        strAddChar(buffer, c);
      } else {
        // Return the char after id, STATE_KEYWORD reads it again
        ungetc(c, source);
        state = STATE_KEYWORD;
      }
      break;
      
    // Keywords
    case STATE_KEYWORD:
      ungetc(c, source);

      // Lone '_' is not an identifier
      if (strCmpStr(buffer, "_") == 0)
        return ERR_LEX;

      if (strCmpStr(buffer, "def") == 0) {
        token->type = TOKEN_DEF;
        return 0;
      }
      if (strCmpStr(buffer, "do") == 0) {
        token->type = TOKEN_DO;
        return 0;
      }
      if (strCmpStr(buffer, "then") == 0) {
        token->type = TOKEN_THEN;
        return 0;
      }
      if (strCmpStr(buffer, "val") == 0) {
        token->type = TOKEN_VAL;
        return 0;
      }
      if (strCmpStr(buffer, "if") == 0) {
        token->type = TOKEN_IF;
        return 0;
      }
      if (strCmpStr(buffer, "else") == 0) {
        token->type = TOKEN_ELSE;
        return 0;
      }
      if (strCmpStr(buffer, "var") == 0) {
        token->type = TOKEN_VAR;
        return 0;
      }
      if (strCmpStr(buffer, "return") == 0) {
        token->type = TOKEN_RETURN;
        return 0;
      }
      if (strCmpStr(buffer, "import") == 0) {
        token->type = TOKEN_IMPORT;
        return 0;
      }
      if (strCmpStr(buffer, "while") == 0) {
        token->type = TOKEN_WHILE;
        return 0;
      }
      if (strCmpStr(buffer, "Int") == 0) {
        token->type = TOKEN_TYPE_INT;
        return 0;
      }
      if (strCmpStr(buffer, "Double") == 0) {
        token->type = TOKEN_TYPE_DOUBLE;
        return 0;
      }
      if (strCmpStr(buffer, "String") == 0) {
        token->type = TOKEN_TYPE_STRING;
        return 0;
      }
      if (strCmpStr(buffer, "Unit") == 0) {
        token->type = TOKEN_UNIT;
        return 0;
      }
      // [AI] Claude (Anthropic): keywords for BOOLTHEN,
      // prompt: "Dopln lexer pre BOOLTHEN podla specifikacie (!, &&, ||, true, false, Boolean)."
      if (strCmpStr(buffer, "Boolean") == 0) {
        token->type = TOKEN_TYPE_BOOLEAN;
        return 0;
      }
      if (strCmpStr(buffer, "true") == 0) {
        token->type = TOKEN_TRUE;
        return 0;
      }
      if (strCmpStr(buffer, "false") == 0) {
        token->type = TOKEN_FALSE;
        return 0;
      }

      // If it's not a keyword then it is an ID
      token->type = TOKEN_ID;
      token->stringValue = strGetStr(buffer);
      return 0;

    // Line comment, behaves as one EOL
    case STATE_COMMENT_LINE:
      if (c == '\n') {
        ungetc(c, stdin);
        state = STATE_START;
        continue;
      }
      if (c == EOF) {
        ungetc(c, stdin);
        state = STATE_START;
        continue;
      }
      break;

    // Block comments (can be nested)
    case STATE_COMMENT_BLOCK:
      if (c == EOF) {
        // Unterminated comment
        return ERR_LEX;
      }
      if (c == '\n') {
        commentNewline = 1;
      } else if (c == '*') {
        next = readChar();
        if (next == '/') {
          depth--;
          if (depth == 0) {
            // Without new line it is a white space, otherwise EOL
            if (commentNewline && scanner.parenDepth == 0)
              state = STATE_COMMENT_BLOCK_END;
            else {
              if (commentNewline)
                token->newLineBefore = 1;
              state = STATE_START;
            }
          }
        } else {
          ungetc(next, source);
        }
      } else if (c == '/') {
        next = readChar();
        if (next == '*')
          depth++;
        else
          ungetc(next, source);
      }
      break;

    // After multi-line block comment only white spaces may follow until EOL
    case STATE_COMMENT_BLOCK_END:
      if (c == ' ' || c == '\t' || c == '\r')
        continue;
      if (c == '\n' || c == EOF) {
        scanner.atLineStart = 1;
        scanner.lastWasEol = 1;
        token->type = TOKEN_EOL;
        return 0;
      }
      if (c == '/') {
        next = readChar();
        if (next == '/') {
          state = STATE_COMMENT_LINE;
          continue;
        }
      }
      // Token after multi-line block comment on the same line
      // is a wrong structure of comment (error 1 by specification)
      return ERR_LEX;

    // String
    case STATE_STRING:
      if (c == '"') {
        token->type = TOKEN_STRING;
        token->stringValue = strGetStr(buffer);
        return 0;
      } else if (c == '\\') {
        state = STATE_STRING_ESCAPE;
      } else if (c >= 32) {
        strAddChar(buffer, c);
      } else {
        // EOF, new line or other control char
        return ERR_LEX;
      }
      break;

    // Escape sequence for string
    case STATE_STRING_ESCAPE:
      if (c == 'n')
        strAddChar(buffer, '\n');
      else if (c == 't')
        strAddChar(buffer, '\t');
      else if (c == 'r')
        strAddChar(buffer, '\r');
      else if (c == '"')
        strAddChar(buffer, '"');
      else if (c == '\\')
        strAddChar(buffer, '\\');
      // Wrong escape sequence
      else
        return ERR_LEX;
      // We are going back
      state = STATE_STRING;
      break;

    // String with 3 """, everything is taken literally
    case STATE_MULTI_STRING:
      if (c == '"') {
        // Count quotes in a row, the last 3 end the string
        int count = 1;
        while ((next = readChar()) == '"')
          count++;
        ungetc(next, source);

        if (count >= 3) {
          for (int i = 0; i < count - 3; i++)
            strAddChar(buffer, '"');
          token->type = TOKEN_STRING;
          token->stringValue = strGetStr(buffer);
          return 0;
        }
        for (int i = 0; i < count; i++)
          strAddChar(buffer, '"');
      } else if (c == EOF) {
        // Unterminated multi line string
        return ERR_LEX;
      } else {
        strAddChar(buffer, c);
      }
      break;

    // Int part of number
    case STATE_NUMBER:
      if (isdigit(c)) {
        strAddChar(buffer, c);
      } else if (c == '_') {
        // Underscore only between two digits
        while ((next = readChar()) == '_')
          ;
        if (!isdigit(next))
          return ERR_LEX;
        strAddChar(buffer, next);
      } else if (c == '.') {
        // Decimal part is mandatory after dot
        next = readChar();
        if (!isdigit(next))
          return ERR_LEX;
        strAddChar(buffer, c);
        strAddChar(buffer, next);
        state = STATE_NUMBER_DOUBLE;
      } else if (c == 'e' || c == 'E') {
        strAddChar(buffer, c);
        state = STATE_NUMBER_EXP_START;
      } else if (isalpha(c)) {
        // e.g. 12abc
        return ERR_LEX;
      } else {
        // Non-zero Int can't start with 0
        if (leadingZero && buffer->length > 1)
          return ERR_LEX;
        ungetc(c, source);
        token->type = TOKEN_NUM;
        token->stringValue = strGetStr(buffer);
        return 0;
      }
      break;

    // Decimal part of number
    case STATE_NUMBER_DOUBLE:
      if (isdigit(c)) {
        strAddChar(buffer, c);
      } else if (c == '_') {
        while ((next = readChar()) == '_')
          ;
        if (!isdigit(next))
          return ERR_LEX;
        strAddChar(buffer, next);
      } else if (c == 'e' || c == 'E') {
        strAddChar(buffer, c);
        state = STATE_NUMBER_EXP_START;
      } else if (c == 'd' || c == 'D') {
        // Optional suffix, not stored in buffer
        next = readChar();
        if (isalnum(next) || next == '_' || next == '.')
          return ERR_LEX;
        ungetc(next, source);
        token->type = TOKEN_DOUBLE_NUM;
        token->stringValue = strGetStr(buffer);
        return 0;
      } else if (isalpha(c) || c == '.') {
        // e.g. 1.5f, 1.5.3
        return ERR_LEX;
      } else {
        ungetc(c, source);
        token->type = TOKEN_DOUBLE_NUM;
        token->stringValue = strGetStr(buffer);
        return 0;
      }
      break;

    // Start of exponent
    case STATE_NUMBER_EXP_START:
      if (c == '+' || c == '-') {
        strAddChar(buffer, c);
        state = STATE_NUMBER_EXP_SIGN;
      } else if (isdigit(c)) {
        strAddChar(buffer, c);
        state = STATE_NUMBER_EXP;
      } else {
        return ERR_LEX;
      }
      break;

    // Exponent after sign, digit is mandatory
    case STATE_NUMBER_EXP_SIGN:
      if (isdigit(c)) {
        strAddChar(buffer, c);
        state = STATE_NUMBER_EXP;
      } else {
        return ERR_LEX;
      }
      break;

    // Exponent digits
    case STATE_NUMBER_EXP:
      if (isdigit(c)) {
        strAddChar(buffer, c);
      } else if (c == '_') {
        while ((next = readChar()) == '_');
        if (!isdigit(next))
          return ERR_LEX;
        strAddChar(buffer, next);
      } else if (c == 'd' || c == 'D') {
        next = readChar();
        if (isalnum(next) || next == '_' || next == '.')
          return ERR_LEX;
        ungetc(next, source);
        token->type = TOKEN_DOUBLE_NUM;
        token->stringValue = strGetStr(buffer);
        return 0;
      } else if (isalpha(c) || c == '.') {
        return ERR_LEX;
      } else {
        ungetc(c, source);
        token->type = TOKEN_DOUBLE_NUM;
        token->stringValue = strGetStr(buffer);
        return 0;
      }
      break;

    default:
      return ERR_LEX;
    }
  }
}