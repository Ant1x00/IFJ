#include <stdio.h>
#include "symtable.h"
#include <string.h>
#include <malloc.h>
#include "error.h"

static char *copyString(const char *s) {
    char *c = malloc(strlen(s) + 1);
    if (c) strcpy(c, s);
    return c;
}

// Returns hash of given string (djb2 hash)
unsigned hash(const char *str) {
    unsigned h = 5381;
    int c;
    while((c = *str++)) 
        h = ((h << 5) + hash) + c;
    return h % SYMTABLE_SIZE; 
}

// Initiation of symtable 
void *symInit(symTableS *t) {
    for(int i = 0; i < SYMTABLE_SIZE; i ++)
        t->items[i] = NULL;
}

// Look up for a node with given name
symNodeS *symNodeLookUp(symTableS *t, const char *name) {
    for (symNodeS *n = t->items[hash(name)]; n != NULL; n->next) {
        if (strcmp(n->name, name) == 0)
            return n;
    }
    return NULL;
}

// Insert a string of given name in to table
symTableS *symTableInsert(symTableS *t, const char *name) {
    if (symnode(t, name) != NULL)
        return NULL;

    symNodeS *n = calloc(1, sizeof(symNodeS));
    if (n == NULL) 
        return ERR_INTERNAL;
    n->name = copyString(name);
    if (n->name == NULL) {
        free(n);
        return NULL;
    }
    n->type = TYPE_UNKNOWN;

    unsigned i = hash(name);
    n->next = t->items[i];
    t->items[i] = n;
    
}

// Free symtable 
void symTableFree(symTableS *t) {
    for (int i = 0; i < SYMTABLE_SIZE; i++) {
        symNodeS *n = t->items[i];
        while(n != NULL) {
            symNodeS *next = n->next;
            free(n->name);
            free(n->paramTypes);
            free(n);
            n = next;
        }
        t->items[i] = NULL;
    }
}