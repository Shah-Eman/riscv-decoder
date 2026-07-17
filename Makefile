CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -g -Iinclude
LDFLAGS =

SRC_DIR = src
OBJ_DIR = build
BIN_DIR = bin

SRC    = $(wildcard $(SRC_DIR)/*.c)
OBJ    = $(SRC:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
TARGET = $(BIN_DIR)/riscv-decoder

.PHONY: all clean test unittest debug release valgrind dirs help

all: dirs $(TARGET)

dirs:
	@mkdir -p $(OBJ_DIR) $(BIN_DIR)

$(TARGET): $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $^
	@echo "Build complete: $@"

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | dirs
	$(CC) $(CFLAGS) -c $< -o $@

# Automatic header-dependency tracking
$(OBJ_DIR)/%.d: $(SRC_DIR)/%.c | dirs
	$(CC) $(CFLAGS) -MM -MT $(OBJ_DIR)/$*.o $< > $@
-include $(OBJ:.o=.d)

debug: CFLAGS += -DDEBUG -O0
debug: all

release: CFLAGS += -O2 -DNDEBUG
release: all

# Run the decoder against every test program
test: all
	@for prog in test/programs/*.hex; do \
		echo "===== $$prog ====="; \
		./$(TARGET) $$prog; \
		echo; \
	done

# Build and run the decoder unit tests (does not need main.c)
unittest: dirs
	$(CC) $(CFLAGS) test/test_decoder.c $(SRC_DIR)/decoder.c -o $(BIN_DIR)/test_decoder
	./$(BIN_DIR)/test_decoder

valgrind: all
	valgrind --leak-check=full --error-exitcode=1 ./$(TARGET) test/programs/mixed.hex

clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)

help:
	@echo "Targets: all, test, unittest, debug, release, valgrind, clean, help"
