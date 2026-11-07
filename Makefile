# Compiler
CC = gcc

# Compiler flags
CFLAGS = -Wall -Wextra -std=c11 -g

# Sources
SOURCES = main.c scanner.c str.c

# Headers
HEADERS = scanner.h str.h error.h

# Output executable
TARGET = my_program

# Build rule
all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

# Clean rule
clean:
	rm -f $(TARGET) *.o

# Phony targets
.PHONY: all clean