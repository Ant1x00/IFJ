#include "token.h"
#include <stdlib.h>
#include <string.h>
#include "error.h"
#include "parser.h"
// [AI-assisted] Author's function, Claude (Anthropic) added string copy and
// error handling, prompt: "Je tato funkcia dostatucujuca pre tokeny?"
int advance(parserS *parser) {
    free(parser->previous.stringValue);
    parser->previous = parser->current;

    int retVal = getNextToken(&parser->buffer, &(parser->current));
    if(retVal != 0) {
        parser->current.stringValue = NULL;
        return retVal;
    } 

    if(parser->current.stringValue != NULL) {
        char *copy = malloc(strlen(parser->current.stringValue) + 1);
        if(copy == NULL) {
            parser->current.stringValue = NULL;
            return ERR_INTERNAL;
        }
        strcpy(copy, parser->current.stringValue);
        parser->current.stringValue = copy;
    }
        
    return 0;
}