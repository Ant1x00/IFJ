# Implementace překladače imperativního jazyka IFJ26
# IFJ 2026/27
# @author xadamo04 Dmitrii Adamovich
# @author xantalm00 Michal Antálek
# @author xsvobol01 Lukáš Svoboda
# [AI] Claude (Anthropic): prompt: "Uprav mi makefile"
# Makefile of the compiler
# Default target "build" creates the compiler binary.

# Compiler
CC = gcc

# Compiler flags
CFLAGS = -Wall -Wextra -std=c11 -g

# Sources of the compiler (add new modules here, e.g. symtable.c, ast.c)
SOURCES = main.c parser.c exprParser.c ast.c seman.c codegen.c scanner.c str.c token.c symtable.c

# Headers
HEADERS = parser.h exprParser.h ast.h seman.h codegen.h symtable.h scanner.h str.h error.h token.h

# Output executable
TARGET = my_program

# Default target: only compile
build: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

# Clean rule
clean:
	rm -f $(TARGET) *.o

.PHONY: build clean