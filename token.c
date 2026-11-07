#include "scanner.h"
#include "token.h"

int advance(tokenParser* parser) {
    parser->next = parser->current;

    string buffer;
    strInit(&buffer);

    getNextToken(&buffer, &(parser->current));

    strFree(&buffer);
}