#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>

typedef enum {
    TYPE_STRING,
    TYPE_INT,
    TYPE_DOUBLE,
    TYPE_UNIT,
    TYPE_UNKNOWN,
    TYPE_ANY,
    TYPE_BOOL
} valType;

typedef enum { 
    SYM_VAR, 
    SYM_VAL,
    SYM_FUNC, 
    SYM_PARAM 
} symKind;

typedef struct symNode {
    char *name;     // Key
    symKind kind;   
    valType type;
    bool defined;
    bool isMain;    
    bool explicitReturnType;
    bool isBuildIn;
    int paramCount;
    valType *paramTypes;

    struct symNode *left;
    struct symNode *right;
    int height;
} symNodeS;

typedef struct {
    symNodeS *root;
} symTableS;

void symTableInit(symTableS *t);
int symTableInsert(symTableS *t, const char *name, symKind kind, valType type);
symNodeS *symTableLookUp(symTableS *t, const char *name);
void symTableFree(symTableS *t);
#endif