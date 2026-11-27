/**
 * Implementace překladače imperativního jazyka IFJ26
 * IFJ 2026/27
 *
 * dynamic length string
 *
 * @author xantalm00 <Jméno Příjmení>
 */
#include <string.h>
#include <malloc.h>
#include "str.h"
#include "error.h"

// How many byte's are allocated
#define STR_LEN_INC 8

// Function will create a new string
int strInit(string *s) {
   if ((s->str = (char*) malloc(STR_LEN_INC)) == NULL)
      return ERR_INTERNAL;
   s->str[0] = '\0';
   s->length = 0;
   s->allocSize = STR_LEN_INC;
   return 0;
}

// Function will free string from memory
void strFree(string *s) {
   free(s->str);
}

// Function will clear buffer
void strClear(string *s) {
   s->str[0] = '\0';
   s->length = 0;
}

// Add character to buffer
int strAddChar(string *s1, char c) {
   if (s1->length + 1 >= s1->allocSize) {
      // Not enough memory, reallocation needed
      if ((s1->str = (char*) realloc(s1->str, s1->length + STR_LEN_INC)) == NULL)
         return ERR_INTERNAL;
      s1->allocSize = s1->length + STR_LEN_INC;
   }
   s1->str[s1->length] = c;
   s1->length++;
   s1->str[s1->length] = '\0';
   return 0;
}

// Appends C string c to the end of s1
int strAddChars(string *s1, char* c) {
   int ret = 0;
   while (*c != '\0') {
      ret = strAddChar(s1, *c);
      if (ret != 0)
         return ret;
      c++;
   }
   return 0;
}

// Copy string from one to another
int strCopyString(string *s1, string *s2) {
   int newLength = s2->length;
   if (newLength >= s1->allocSize)
   {
      // There is not enough space we need to reallocate
      if ((s1->str = (char*) realloc(s1->str, newLength + 1)) == NULL)
         return ERR_INTERNAL;
      s1->allocSize = newLength + 1;
   }
   strcpy(s1->str, s2->str);
   s1->length = newLength;
   return 0;
}

// Compering 2 string
int strCmpString(string *s1, string *s2) {
   return strcmp(s1->str, s2->str);
}

// Returning string
char *strGetStr(string *s) { 
   return s->str; 
}

// Compering string with a char
int strCmpStr(string *s1, char* s2) {
   return strcmp(s1->str, s2);
}

// Returning length of string
int strGetLength(string *s) {
   return s->length;
}

