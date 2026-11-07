/**
 * IFJ 2026/27
 *
 * Scanner test: reads source from stdin and prints all tokens.
 * One output line = one logical line of the source (EOL ends the line).
 */
#include "error.h"
#include "scanner.h"
#include "str.h"
#include <stdio.h>

/**
 * Returns readable name of the token type, or NULL for types
 * that are printed only as a number.
 */
static const char *tokenName(int type) {
  switch (type) {
  case TOKEN_EOL:
    return "EOL";
  case TOKEN_INDENT:
    return "INDENT";
  case TOKEN_DEDENT:
    return "DEDENT";
  case TOKEN_EOF:
    return "EOF";
  case TOKEN_ID:
    return "ID";
  case TOKEN_NUM:
    return "INT";
  case TOKEN_DOUBLE_NUM:
    return "DOUBLE";
  case TOKEN_STRING:
    return "STRING";
  default:
    return NULL;
  }
}

int main(void) {
  string buffer;
  tokenS token;

  if (strInit(&buffer) != 0) {
    fprintf(stderr, "strInit failed\n");
    return ERR_INTERNAL;
  }
  if (scannerInit() != 0) {
    fprintf(stderr, "scannerInit failed\n");
    strFree(&buffer);
    return ERR_INTERNAL;
  }

  int result = 0;
  while (1) {
    result = getNextToken(&buffer, &token);
    if (result != 0) {
      printf("\nERROR %d\n", result);
      break;
    }

    // Token name or its number
    const char *name = tokenName(token.type);
    if (name != NULL)
      printf("%s", name);
    else
      printf("T%d", token.type);

    // Value of identifiers and literals
    if (token.value.stringValue != NULL)
      printf("(%s)", token.value.stringValue);

    // EOL and EOF end the output line
    if (token.type == TOKEN_EOL || token.type == TOKEN_EOF)
      printf("\n");
    else
      printf(" ");

    if (token.type == TOKEN_EOF)
      break;
  }

  scannerFree();
  strFree(&buffer);
  return result;
}