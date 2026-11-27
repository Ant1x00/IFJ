/**
 * Implementace překladače imperativního jazyka IFJ26
 * IFJ 2026/27
 *
 * Definiotion of all posible errors.
 *
 * @author xantalm00 <Jméno Příjmení>
 */
#ifndef ERROR_H
#define ERROR_H

#define ERR_LEX 1        // Lexical error
#define ERR_SYN 2        // Syntax error
#define ERR_SEM_UNDEF 3  // Undefined function/variable
#define ERR_SEM_REDEF 4  // Redefinition
#define ERR_SEM_PARAM 5  // Unexpected number of arguments of funtion or their type
#define ERR_SEM_TYPE 6   // Type incompatibility
#define ERR_SEM_ASSIGN 7 // Assignment to val or function parameter
#define ERR_SEM_OTHER 10 // Other semantic error (return, match, zero step)
#define ERR_INTERNAL 99  // Internal error

#endif
