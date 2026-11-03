# avibe.library bauen (Cross-Compiler auf dem Debian-Rechner)
#
#   make -C library          -> library/bin/avibe.library
#   make -C library test     -> library/bin/avibe_library_test
#   make -C library clean
#
# Installation auf dem Amiga: avibe.library nach LIBS: kopieren, "Avail FLUSH".
# Der Tokenizer (src/avibe_highlight.c) ist reines C und wird auf dem
# Entwicklungsrechner mit tests/highlight_test.c getestet (siehe ENTWICKLUNG.md).

CC      := ppc-amigaos-gcc
# -fno-tree-loop-distribute-patterns: die Bibliothek hat kein libc; ohne diesen
# Schalter macht der Compiler aus Kopier-/Nullschleifen Aufrufe von memcpy und
# memset, und der Linker zieht dann libc.a mit (undefined reference to INewlib).
CFLAGS  := -O2 -Wall -fno-tree-loop-distribute-patterns -Iinclude -Isrc
OBJDIR  := obj
BINDIR  := bin

LIB_SRC := src/init.c src/avibe_main.c src/avibe_version.c \
	src/avibe_highlight.c src/avibe_symbols.c src/avibe_highlight_api.c
LIB_OBJ := $(LIB_SRC:src/%.c=$(OBJDIR)/%.o)

all: $(BINDIR)/avibe.library

$(OBJDIR)/%.o: src/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BINDIR)/avibe.library: $(LIB_OBJ) | $(BINDIR)
	$(CC) -nostartfiles -o $@ $(LIB_OBJ)

# init.c bindet Versionsdatei und Vektortabelle ein
$(OBJDIR)/init.o: src/avibe.library_rev.h src/avibe_vectors.c include/interfaces/avibe.h

test: $(BINDIR)/avibe_library_test

$(BINDIR)/avibe_library_test: test/avibe_library_test.c | $(BINDIR)
	$(CC) $(CFLAGS) -o $@ $<

$(OBJDIR) $(BINDIR):
	mkdir -p $@

clean:
	rm -rf $(OBJDIR) $(BINDIR)

.PHONY: all test clean
