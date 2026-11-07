#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>
#define SYMTABLE_SIZE 101

typedef enum {
    TYPE_STRING,
    TYPE_INT,
    TYPE_DOUBLE,
    TYPE_UNIT,
    TYPE_UNKNOWN
} valType;

typedef enum { 
    SYM_VAR, 
    SYM_FUNC, 
    SYM_PARAM 
} symKind;

typedef struct SymNode {
    char *name;     // Key
    symKind kind;   
    valType type;
    bool defined;
    bool isMain;    
    int paramCount;
    valType *paramTypes;

    struct SymNode *next;
} symNodeS;

typedef struct {
    symNodeS *items[SYMTABLE_SIZE];
} symTableS;

void tableInit(symTableS *t);
#endif