/**
 * Implementace překladače imperativního jazyka IFJ26
 * IFJ 2026/27
 *
 * Compiler entry point: reads source from stdin, runs the parser
 * and returns the error code (0 = OK).
 *
 * @author xadamo04 Dmitrii Adamovich
 * @author xantalm00 Michal Antálek
 * @author xsvobol01 Lukáš Svoboda
 */
#include "error.h"
#include "parser.h"
#include "scanner.h"
#include <stdio.h>
#include <stdlib.h>
#include "codegen.h"
#include "seman.h"
// [AI] Claude (Anthropic): prompt: "toto mam main uprav mi na to aby som to otestoval"
int main(void) {
  if (scannerInit() != 0) {
    fprintf(stderr, "scannerInit failed\n");
    return ERR_INTERNAL;
  }

  // Lexical and syntax analysis, builds AST
  astNode *program = NULL;
  int result = parse(&program);
  scannerFree();

  // Debug: print AST to stderr if env. variable IFJ_AST is set,
  // e.g. IFJ_AST=1 ./my_program < file (stdout stays clean for the code)
  if (result == 0 && getenv("IFJ_AST") != NULL)
    astPrint(program, 0);
  // Semantic analysis (errors 3-7, 10), fills exprType in AST
  if (result == 0)
    result = semantic(program);

  // Code generation to stdout, only for a correct program
  if (result == 0)
    result = generate(program);

  astFreeAll();

  // Debug output to stderr, does not affect generated code on stdout
  if (result != 0)
    fprintf(stderr, "Error %d\n", result);

  return result;
}
