CC := ppc-amigaos-gcc
SDK_LIBDIR := /usr/local/amiga/ppc-amigaos/SDK/newlib/lib
SRC := src/main.c src/avibe_menu.c src/avibe_windows.c src/avibe_editor.c \
	src/avibe_file.c src/avibe_req.c src/avibe_setup.c src/avibe_document.c \
	src/avibe_search.c src/avibe_ui_state.c src/avibe_debounce.c \
	src/avibe_workspace.c src/avibe_shell.c src/avibe_findall.c
TARGET := Avibe_Coder
CFLAGS := -Wall -Wextra -O2 -Iinc
LDFLAGS := -L$(SDK_LIBDIR) -lauto

TIMESTAMP := $(shell date +%Y%m%d_%H%M%S)
DEV_BIN := $(TARGET)_$(TIMESTAMP)
DEV_LOG := $(DEV_BIN).log

.PHONY: dev prod clean

dev:
	@printf '%s\n' "Avibe Coder DEV Build $(TIMESTAMP)" > build.log
	@printf '%s\n' "Programm: $(DEV_BIN)" >> build.log
	@$(CC) $(CFLAGS) -DAVIBE_DEV \
		-DAVIBE_LOG_PATH='"$(DEV_LOG)"' \
		-o "$(DEV_BIN)" $(SRC) $(LDFLAGS) >> build.log 2>&1 || \
		{ cat build.log; exit 1; }
	@cat build.log
	@touch "$(DEV_LOG)"
	@printf '%s\n' "Testprogramm: $(DEV_BIN)" "Logdatei: $(DEV_LOG)"

prod:
	@printf '%s\n' "Avibe Coder PROD Build" > build.log
	@mkdir -p build
	@printf '%s\n' "Ziel: build/$(TARGET)" >> build.log
	@$(CC) $(CFLAGS) -o "build/$(TARGET)" \
		$(SRC) $(LDFLAGS) >> build.log 2>&1 || \
		{ cat build.log; exit 1; }
	@cat build.log
	@printf '%s\n' "Produktionsprogramm: build/$(TARGET)"

clean:
	@rm -f "$(TARGET)"_????????_?????? "$(TARGET)"_????????_??????.log
