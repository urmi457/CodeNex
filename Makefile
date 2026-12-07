CC      = gcc
CFLAGS  = -Wall -g -Isrc/ast -Isrc/symbol_table -Isrc/semantic -Isrc/codegen -Ibuild
TARGET  = codenex
BUILD   = build

SOURCES = src/main.c src/ast/ast.c src/symbol_table/symtab.c src/semantic/semantic.c src/codegen/tac.c
GENERATED = $(BUILD)/parser.tab.c $(BUILD)/lex.yy.c

all: $(TARGET)

$(BUILD)/parser.tab.c $(BUILD)/parser.tab.h: src/parser/parser.y
	mkdir -p $(BUILD)
	bison -d -o $(BUILD)/parser.tab.c src/parser/parser.y

$(BUILD)/lex.yy.c: src/lexer/lexer.l $(BUILD)/parser.tab.h
	flex -o $(BUILD)/lex.yy.c src/lexer/lexer.l

$(TARGET): $(SOURCES) $(GENERATED)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCES) $(GENERATED)

test: $(TARGET)
	bash tests/run_tests.sh

clean:
	rm -rf $(BUILD) $(TARGET)

.PHONY: all test clean
