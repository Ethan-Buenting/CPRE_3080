# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -g -pthread

# Files
SRCS = appserver.c Bank.c
OBJS = $(SRCS:.c=.o)
HEADERS = appserver.h Bank.h

# Output
TARGET = appserver

# Default target
all: $(TARGET)

# Build the target
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

# Clean object files and binary
clean:
	rm -f $(OBJS) $(TARGET)

# Optional: Rebuild everything from scratch
rebuild: clean all