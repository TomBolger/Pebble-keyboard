# Host tests of the parts that do not need an SDK: the layout, the text editing and the words.
#   make -C tests
CC ?= cc
CFLAGS = -std=c11 -Wall -Wextra -Werror -O1 -g -DKEYBOARD_HOST -I../src/c
SRC = ../src/c

all: test_layout test_text test_words
	./test_layout
	./test_text
	./test_words

test_layout: test_layout.c check.h $(SRC)/kb_layout.c $(SRC)/kb_layout.h
	$(CC) $(CFLAGS) -o $@ test_layout.c $(SRC)/kb_layout.c

test_text: test_text.c check.h $(SRC)/kb_text.c $(SRC)/kb_text.h
	$(CC) $(CFLAGS) -o $@ test_text.c $(SRC)/kb_text.c

test_words: test_words.c check.h $(SRC)/kb_words.c $(SRC)/kb_words.h $(SRC)/kb_layout.c
	$(CC) $(CFLAGS) -o $@ test_words.c $(SRC)/kb_words.c $(SRC)/kb_layout.c

clean:
	rm -f test_layout test_text test_words layout_dump

.PHONY: all clean
