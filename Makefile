CC := clang
INCLUDE := include

CFLAGS := -g -fsanitize=address -Wall -I./$(INCLUDE) -I./$(INCLUDE)/standalone
SRC := src
BUILD := build

TESTS := src/tests

HEADERS := $(shell find $(INCLUDE) -name '*.h' -not -path "*/standalone/*")
OBJECTS := $(patsubst $(INCLUDE)/%.h, $(BUILD)/%.o, $(HEADERS))

.PHONY: clean init all

all : init dmsn

dmsn : $(SRC)/dmsn.c $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^

init :
	mkdir -p build
	rsync -a --include='*/' --exclude='*' --exclude='/standalone' ./$(INCLUDE)/ ./$(BUILD)/


$(BUILD)/%.o : $(SRC)/%.c $(INCLUDE)/%.h
	$(CC) $(CFLAGS) -c -o $@ $<


clean :
	rm -f *.o
	rm -f validator/*.o
	rm -f hash_table/*.o
	rm -f error_handling/*.o
	rm -f dimension-IR/*.o
	rm -rf dmsn.dSYM

hashtest : $(TESTS)/hashtest.c $(BUILD)/hash_table/hash_table.o
	$(CC) $(CFLAGS) -o $@ $^

sequencetest : $(TESTS)/sequencetest.c $(BUILD)/tokenizer.o $(BUILD)/hash_table/hash_table.o \
$(BUILD)/printing.o $(BUILD)/context.o $(BUILD)/error_handling/error_manager.o $(BUILD)/printing.o \
$(BUILD)/context.o $(BUILD)/hash_table/pattern_trie.o \
$(BUILD)/construct_utils.o $(BUILD)/comparison/match.o $(BUILD)/comparison/comparison.o
	$(CC) $(CFLAGS) -o $@ $^

tokentest: $(TESTS)/tokentest.c $(BUILD)/tokens/tokenizer.o $(BUILD)/hash_table/hash_table.o \
$(BUILD)/parser/expression.o $(BUILD)/sequence.o $(BUILD)/expression_builder.o \
$(BUILD)/construct_utils.o $(BUILD)/printing.o $(BUILD)/hash_table/pattern_trie.o \
$(BUILD)/initialization.o $(BUILD)/context.o $(BUILD)/hash_table/construct_hashing.o \
$(BUILD)/comparison/comparison.o $(BUILD)/comparison/match.o
	$(CC) $(CFLAGS) -o $@ $^

memory_test: $(TESTS)/memory_test.c $(BUILD)/memory/string_arena.o $(BUILD)/memory/arena_allocation.o
	$(CC) $(CFLAGS) -o $@ $^