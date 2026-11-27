/**
 * Implementace překladače imperativního jazyka IFJ26
 * IFJ 2026/27
 *
 * dynamic length string
 *
 * @author xantalm00 <Jméno Příjmení>
 */

#ifndef STR_H
#define STR_H

typedef struct
{
  char* str;		  // Place for string with ending '\0'
  int length;		  // Length of string
  int allocSize;  // Allocaction size
} string;

/**
 * @brief initiate string
 * 
 * @param s name of the string
 * @return internal error if bad allocation 
 */
int strInit(string *s);

/**
 * @brief Disallocate string
 * 
 * @param s name of the string 
 */
void strFree(string *s);

/**
 * @brief clear string
 * 
 * @param s name of the string 
 */
void strClear(string *s);

/**
 * @brief Add character to string
 * 
 * @param s1 name of the string 
 * @param c name of the character
 */
int strAddChar(string *s1, char c);

/**
 * @brief Add characters to string
 * 
 * @param s1 name of the string 
 * @param c name of the character
 */
int strAddChars(string *s1, char *c);

/**
 * @brief copy string from one to another
 * 
 * @param s1 name of the first string
 * @param s2 name of the secound string
 */
int strCopyString(string *s1, string *s2);

/**
 * @brief compare 2 strings
 * 
 * @param s1 pointer on the first string
 * @param s2 pointer on the secound string
 */
int strCmpString(string *s1, string *s2);

/**
 * @brief compare string with a char
 * 
 * @param s1 pointer at string
 * @param s2 pointer at char
 */
int strCmpStr(string *s1, char* s2);

/**
 * @brief length of string
 * 
 * @param s1 pointer at string
 * @return length of string
 */
int strGetLength(string *s);

/**
 * @brief get classic string
 *
 * @param s pointer to struct string
 * @return classic string
 */
char *strGetStr(string *s);

#endif