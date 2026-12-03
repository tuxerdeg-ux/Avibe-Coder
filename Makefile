CC := ppc-amigaos-gcc
SDK_LIBDIR := /usr/local/amiga/ppc-amigaos/SDK/newlib/lib
SRC := src/main.c src/avibe_menu.c src/avibe_windows.c src/avibe_editor.c src/avibe_editcmd.c src/avibe_gotowin.c src/avibe_recent.c src/avibe_projset.c src/avibe_drop.c src/avibe_lookup.c src/avibe_nav.c src/avibe_navhist.c src/avibe_help.c src/avibe_defindex.c \
	src/avibe_file.c src/avibe_req.c src/avibe_setup.c src/avibe_document.c \
	src/avibe_ui_state.c src/avibe_debounce.c \
	src/avibe_workspace.c src/avibe_shell.c src/avibe_findall.c src/avibe_regex.c src/avibe_check.c src/avibe_prefs.c src/avibe_autosave.c \
	src/avibe_syntax.c src/avibe_symlist.c \
	src/avibe_project.c src/avibe_projectfile.c src/avibe_projectgen.c src/avibe_toolchain.c src/avibe_wizard.c src/avibe_buildparse.c src/avibe_runner.c src/avibe_build.c src/avibe_treeops.c src/avibe_import.c src/avibe_locale.c src/avibe_msg.c src/avibe_toolbar.c src/avibe_toolbar_png.c
TARGET := Avibe_Coder
CFLAGS := -Wall -Wextra -O2 -Iinc -Ilibrary/include -idirafter editor_mcc/include
LDFLAGS := -L$(SDK_LIBDIR) -lauto

TIMESTAMP := $(shell date +%Y%m%d_%H%M%S)
DEV_BIN := $(TARGET)_$(TIMESTAMP)
DEV_LOG := $(DEV_BIN).log

.PHONY: dev prod release clean catalogs libs all-dev

# AvibeEditor.mcc und avibe.library neu bauen (bauen 'dev' nicht mit):
#   make libs      -> editor_mcc/mcc/bin_os4/AvibeEditor.mcc, library/bin/avibe.library
#   make all-dev   -> libs und danach dev
libs:
	$(MAKE) -C editor_mcc/mcc OS=os4
	$(MAKE) -C library

all-dev: libs dev

dev:
	@printf '%s\n' "Avibe Coder DEV Build $(TIMESTAMP)" > build.log
	@printf '%s\n' "Programm: $(DEV_BIN)" >> build.log
	@$(CC) $(CFLAGS) -DAVIBE_DEV \
		-DAVIBE_LOG_PATH='"$(DEV_LOG)"' \
		-o "$(DEV_BIN)" $(SRC) $(LDFLAGS) >> build.log 2>&1 || \
		{ cat build.log; exit 1; }
	@cat build.log
	@touch "$(DEV_LOG)"
	@mkdir -p Help && cp -r dist/Help/. Help/
	@printf '%s\n' "Testprogramm: $(DEV_BIN)" "Logdatei: $(DEV_LOG)"

# Testversion fuer andere Anwender: DEV-Build (schreibt ein Log neben das
# Programm) plus MCC, LIESMICH und Lizenz in einem Ordner.
VERSION := $(shell awk '/^#define AVIBE_VERSION_MAJOR /{a=$$3} /^#define AVIBE_VERSION_MINOR /{b=$$3} END{print a"."b}' inc/avibe_version.h)
REL_DIR := release/Avibe_Coder_$(VERSION)
MCC_BIN := editor_mcc/mcc/bin_os4/AvibeEditor.mcc
LIB_BIN := library/bin/avibe.library

# Kataloge neu erzeugen (aendert inc/avibe_msg.h, src/avibe_msg.c, dist/Catalogs/*):
# noetig nach Aenderungen in catalogs/avibe.cd oder catalogs/*.ct. Braucht python3.
catalogs:
	python3 tools/catalog.py
	python3 tests/catalog_check.py

release:
	@printf '%s\n' "Avibe Coder Release $(VERSION)" > build.log
	@rm -rf "$(REL_DIR)"
	@mkdir -p "$(REL_DIR)"
	@$(CC) $(CFLAGS) -DAVIBE_DEV \
		-DAVIBE_LOG_PATH='"PROGDIR:Avibe_Coder.log"' \
		-o "$(REL_DIR)/$(TARGET)" $(SRC) $(LDFLAGS) >> build.log 2>&1 || \
		{ cat build.log; exit 1; }
	@cat build.log
	@cp dist/LIESMICH.txt "$(REL_DIR)/LIESMICH.txt"
	@cp editor_mcc/COPYING "$(REL_DIR)/COPYING"
	@cp -r dist/Catalogs "$(REL_DIR)/Catalogs"
	@cp -r dist/Help "$(REL_DIR)/Help"
	@if [ -f "$(MCC_BIN)" ]; then cp "$(MCC_BIN)" "$(REL_DIR)/"; \
	else echo "HINWEIS: $(MCC_BIN) fehlt: erst 'make OS=os4' in editor_mcc/mcc"; fi
	@if [ -f "$(LIB_BIN)" ]; then cp "$(LIB_BIN)" "$(REL_DIR)/"; \
	else echo "HINWEIS: $(LIB_BIN) fehlt: erst 'make -C library' (ohne Bibliothek keine Syntaxfaerbung)"; fi
	@cd release && rm -f "Avibe_Coder_$(VERSION).lha" "Avibe_Coder_$(VERSION).zip"; \
	if command -v lha >/dev/null 2>&1 && \
	   lha -ao5 "Avibe_Coder_$(VERSION).lha" "Avibe_Coder_$(VERSION)" >/dev/null 2>&1 && \
	   [ -f "Avibe_Coder_$(VERSION).lha" ]; then \
		echo "Archiv: release/Avibe_Coder_$(VERSION).lha"; \
	elif command -v zip >/dev/null 2>&1 && \
	     zip -qr "Avibe_Coder_$(VERSION).zip" "Avibe_Coder_$(VERSION)"; then \
		echo "Archiv: release/Avibe_Coder_$(VERSION).zip (kein lha zum Packen verfuegbar)"; \
	else \
		echo "HINWEIS: weder lha (zum Packen) noch zip verfuegbar: Ordner $(REL_DIR) von Hand packen"; \
	fi
	@printf '%s\n' "Testversion: $(REL_DIR)"

# Fertige Auslieferung ohne Logdatei, ohne Handarbeit: baut zuerst AvibeEditor.mcc
# und avibe.library (make libs), dann das Programm und legt alles zusammen mit
# LIESMICH, COPYING, Catalogs und Help in build/Avibe_Coder_<Version>/ ab
# (plus .lha oder .zip). Die Toolbar-Symbole stecken im Programm (kein Pics noetig).
PROD_DIR := build/Avibe_Coder_$(VERSION)

prod: libs
	@printf '%s\n' "Avibe Coder PROD Build $(VERSION)" > build.log
	@rm -rf "$(PROD_DIR)"
	@mkdir -p "$(PROD_DIR)"
	@printf '%s\n' "Ziel: $(PROD_DIR)/$(TARGET)" >> build.log
	@$(CC) $(CFLAGS) -o "$(PROD_DIR)/$(TARGET)" \
		$(SRC) $(LDFLAGS) >> build.log 2>&1 || \
		{ cat build.log; exit 1; }
	@cat build.log
	@cp dist/LIESMICH.txt "$(PROD_DIR)/LIESMICH.txt"
	@cp editor_mcc/COPYING "$(PROD_DIR)/COPYING"
	@cp -r dist/Catalogs "$(PROD_DIR)/Catalogs"
	@cp -r dist/Help "$(PROD_DIR)/Help"
	@cp "$(MCC_BIN)" "$(PROD_DIR)/"
	@cp "$(LIB_BIN)" "$(PROD_DIR)/"
	@cd build && rm -f "Avibe_Coder_$(VERSION).lha" "Avibe_Coder_$(VERSION).zip"; \
	if command -v lha >/dev/null 2>&1 && \
	   lha -ao5 "Avibe_Coder_$(VERSION).lha" "Avibe_Coder_$(VERSION)" >/dev/null 2>&1 && \
	   [ -f "Avibe_Coder_$(VERSION).lha" ]; then \
		echo "Archiv: build/Avibe_Coder_$(VERSION).lha"; \
	elif command -v zip >/dev/null 2>&1 && \
	     zip -qr "Avibe_Coder_$(VERSION).zip" "Avibe_Coder_$(VERSION)"; then \
		echo "Archiv: build/Avibe_Coder_$(VERSION).zip (kein lha zum Packen verfuegbar)"; \
	else \
		echo "HINWEIS: weder lha (zum Packen) noch zip verfuegbar: Ordner $(PROD_DIR) von Hand packen"; \
	fi
	@printf '%s\n' "Produktionsversion: $(PROD_DIR)"

clean:
	@rm -f "$(TARGET)"_????????_?????? "$(TARGET)"_????????_??????.log
