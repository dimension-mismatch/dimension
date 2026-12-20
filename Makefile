CC := clang
INCLUDE := include

CFLAGS := -g -fsanitize=address -Wall -I./$(INCLUDE) -I./$(INCLUDE)/standalone
SRC := src
BUILD := build

TESTS := src/tests

HEADERS := $(shell find $(INCLUDE) -name '*.h' -not -path "*/standalone/*")
OBJECTS := $(patsubst $(INCLUDE)/%.h, $(BUILD)/%.o, $(HEADERS))

ERROR_SRC := txt/errors.txt
ERROR_NAMES := $(INCLUDE)/standalone/error_names.h
ERROR_INDEX := $(INCLUDE)/standalone/error_index.h

INSTR_SRC := txt/instructions.txt
INSTR_NAMES := $(INCLUDE)/dimension-IR/instruction_names.h
INSTR_INDEX := $(SRC)/dimension-IR/instruction_names.c

.PHONY: clean init all

all : init enames inames dmsn

enames : $(ERROR_NAMES)

inames : $(INSTR_NAMES)

dmsn : $(SRC)/dmsn.c $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^

init : 
	mkdir -p build
	rsync -a --include='*/' --exclude='*' --exclude='/standalone' ./$(INCLUDE)/ ./$(BUILD)/


$(BUILD)/%.o : $(SRC)/%.c $(INCLUDE)/%.h
	$(CC) $(CFLAGS) -c -o $@ $<


clean :
	rm -rf build
	rm -rf dmsn.dSYM
	rm -f dmsn
	rm -f hashtest

hashtest : $(TESTS)/hashtest.c $(BUILD)/hash_table/hash_table.o $(BUILD)/hash_table/fnv_hash.o $(BUILD)/hash_table/symbol_table.o
	$(CC) $(CFLAGS) -o $@ $^

sequencetest : $(TESTS)/sequencetest.c $(BUILD)/tokenizer.o $(BUILD)/hash_table/hash_table.o \
$(BUILD)/printing.o $(BUILD)/context.o $(BUILD)/error_handling/error_manager.o $(BUILD)/printing.o \
$(BUILD)/context.o $(BUILD)/hash_table/pattern_trie.o \
$(BUILD)/construct_utils.o $(BUILD)/comparison/match.o $(BUILD)/comparison/comparison.o
	$(CC) $(CFLAGS) -o $@ $^

tokentest: $(TESTS)/tokentest.c $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^

memory_test: $(TESTS)/memory_test.c $(BUILD)/memory/string_arena.o $(BUILD)/memory/arena_allocation.o
	$(CC) $(CFLAGS) -o $@ $^



index: $(SRC)/error_handling/index.c 
	$(CC) -o $@ $<

IRindex: $(SRC)/dimension-IR/index.c
	$(CC) -o $@ $<

$(ERROR_NAMES): $(ERROR_SRC) index
	./index $(ERROR_SRC) $(ERROR_NAMES) $(ERROR_INDEX)

$(INSTR_NAMES) : $(INSTR_SRC) IRindex
	./IRindex $(INSTR_SRC) $(INSTR_NAMES) $(INSTR_INDEX)