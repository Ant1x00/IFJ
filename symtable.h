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
    bool isBuiltIn;
    int paramCount;
    valType *paramTypes;

    struct symNode *left;
    struct symNode *right;
    int height;
} symNodeS;

typedef struct {
    symNodeS *root;
} symTableS;

typedef struct scopeNode {
    symTableS table;
    struct scopeNode *next;
} scopeNodeS;

typedef struct {
    scopeNodeS *top;
} scopeStackS;

void symTableInit(symTableS *t);
int symTableInsert(symTableS *t, const char *name, symKind kind, valType type);
int symTableInsertFunc(symTableS *t, const char *name,
                        valType returnType, int paramCount,
                        const valType *paramTypes, bool explicitReturn,
                        bool isBultIn, bool isMain);
int symTableAddBuiltIns(symTableS *t);
symNodeS *symTableLookUp(symTableS *t, const char *name);
void symTableFree(symTableS *t);


void scopeStackInit(scopeStackS *s);
bool scopeStackEmpty(scopeStackS *s);
int scopeStackPush(scopeStackS *s);
int scopeStackInsert(scopeStackS *s, const char *name, symKind kind, valType type);
symNodeS *scopeStackLookUp(scopeStackS *s, const char *name);
void scopeStackPop(scopeStackS *s);
void scopeStackFree(scopeStackS *s);
#endif