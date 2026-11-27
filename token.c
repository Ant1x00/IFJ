/**
 * Implementace překladače imperativního jazyka IFJ26
 * IFJ 2026/27
 *
 * Moving between tokens for the parser.
 *
 * @author xantalm00 <Jméno Příjmení>
 */
#include "token.h"
#include <stdlib.h>
#include <string.h>
#include "error.h"
#include "parser.h"
// [AI-assisted] Author's function, Claude (Anthropic) added string copy and
// error handling, prompt: "Je tato funkcia dostatucujuca pre tokeny?"
// Moves to the next token: current becomes previous and a new token is read.
int advance(parserS *parser) {
    // Old previous is not needed
    free(parser->previous.stringValue);
    parser->previous = parser->current;

    // Read the next token
    int retVal = getNextToken(&parser->buffer, &(parser->current));
    if(retVal != 0) {
        parser->current.stringValue = NULL;
        return retVal;
    } 

    // Copy text of the token (ID, number, string) from the buffer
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