# IFJ 2026/27 - Makefile
# Default target "build" creates the compiler binary.

# Compiler
CC = gcc

# Compiler flags
CFLAGS = -Wall -Wextra -std=c11 -g

# Sources of the compiler (add new modules here, e.g. symtable.c, ast.c)
SOURCES = main.c parser.c scanner.c str.c token.c

# Headers
HEADERS = parser.h scanner.h str.h error.h token.h

# Output executable
TARGET = my_program

# Default target: only compile
build: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

# Scanner test program (separate main)
scanner_test: scanner_test.c scanner.c str.c scanner.h str.h error.h
	$(CC) $(CFLAGS) scanner_test.c scanner.c str.c -o scanner_test

# Clean rule
clean:
	rm -f $(TARGET) scanner_test *.o

# Phony targets
.PHONY: build test clean