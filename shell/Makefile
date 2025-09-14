CC = gcc
CFLAGS = -g -Wall -Wextra -I.

# Directories
SRC_DIR = src
INCLUDE_DIR = include
OBJ_DIR = obj

# Find all .c files in the source directory
SRCS = $(wildcard $(SRC_DIR)/*.c)

# Generate object file names in the object directory
OBJS = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))

# The name of the final executable
TARGET = shell.out

# Default target: build the executable
all: $(TARGET)

# Rule to link the object files into the final executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

# Rule to compile a .c file from src/ into a .o file in obj/
# It also creates the obj/ directory if it doesn't exist
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Rule to create the object directory
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

# Rule to clean up build files
clean:
	rm -rf $(OBJ_DIR) $(TARGET)

# Phony targets
.PHONY: all clean
