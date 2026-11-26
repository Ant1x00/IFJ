/**
 * IFJ 2026/27
 *
 * Compiler entry point: reads source from stdin, runs the parser
 * and returns the error code (0 = OK).
 */
#include "error.h"
#include "parser.h"
#include "scanner.h"
#include <stdio.h>
#include "ast.h"

// [AI] Claude (Anthropic): prompt: "toto mam main uprav mi na to aby som to otestoval"
int main(void) {
  if (scannerInit() != 0) {
    fprintf(stderr, "scannerInit failed\n");
    return ERR_INTERNAL;
  }

    astNode *program = NULL;
    int result = parse(&program);

  scannerFree();
  astFreeAll();
  // Debug output to stderr, does not affect generated code on stdout
  if (result != 0)
    fprintf(stderr, "Error %d\n", result);

  return result;
}
