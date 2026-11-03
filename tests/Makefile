# AUTOMATISCH ERZEUGT von Avibe Coder - nicht von Hand aendern!
# Der Assistent schreibt diese Datei aus allen *.c im Projektordner neu.
# Eigene Einstellungen und Regeln gehoeren in Makefile.user,
# Compiler- und Linkeroptionen auch in Avibe.project (cflags, ldflags).
# Wer dieses Makefile selbst pflegen will, loescht die erste Zeile.

CC := gcc
RM := Delete
RMFLAGS := QUIET FORCE
TARGET := Avibe_Coder
CFLAGS := -Wall -Wextra -O2 -Iinc -MMD -MP -ISDK:Include/include_h -Ieditor_mcc/include -Ieditor_mcc/include/clib -Ieditor_mcc/include/defines -Ieditor_mcc/include/inline -Ieditor_mcc/include/inline4 -Ieditor_mcc/include/interfaces -Ieditor_mcc/include/libraries -Ieditor_mcc/include/mui -Ieditor_mcc/include/ppcinline -Ieditor_mcc/include/pragmas -Ieditor_mcc/include/proto -Ieditor_mcc/mcc -Iinc -Iinclude/inline4 -Iinclude/interfaces -Iinclude/proto -Ilibrary/build-version-api -Ilibrary/build-version-api/include -Ilibrary/build-version-api/include/interfaces -Ilibrary/build-version-api/include/proto -Ilibrary/generated/avibe_files -Ilibrary/header-test/include/interfaces -Ilibrary/header-test/include/proto -Ilibrary/include -Ilibrary/include/interfaces -Ilibrary/include/proto -Ilibrary/src -Itests/stub/exec
LDFLAGS := -LSDK:local/newlib/lib
SRC := editor_mcc/include/mccclass_68k.c editor_mcc/include/mccinit.c editor_mcc/include/shellstart.c editor_mcc/mcc/AllocBitMap.c editor_mcc/mcc/BlockOperators.c editor_mcc/mcc/CaseConversion.c editor_mcc/mcc/ClipboardServer.c editor_mcc/mcc/ColorOperators.c editor_mcc/mcc/Debug.c editor_mcc/mcc/Dispatcher.c editor_mcc/mcc/EditorStuff.c editor_mcc/mcc/ExportBlock.c editor_mcc/mcc/ExportHook.c editor_mcc/mcc/ExportText.c editor_mcc/mcc/Folding.c editor_mcc/mcc/GetSetAttrs.c editor_mcc/mcc/Grow.c editor_mcc/mcc/HandleARexx.c editor_mcc/mcc/HandleInput.c editor_mcc/mcc/ImportHook.c editor_mcc/mcc/ImportText.c editor_mcc/mcc/InitConfig.c editor_mcc/mcc/Keybindings.c editor_mcc/mcc/Methods.c editor_mcc/mcc/MixedFunctions.c editor_mcc/mcc/Navigation.c editor_mcc/mcc/NewGfx.c editor_mcc/mcc/Pointer.c editor_mcc/mcc/PrintLineWithStyles.c editor_mcc/mcc/Search.c editor_mcc/mcc/SetBlock.c editor_mcc/mcc/SpellChecker.c editor_mcc/mcc/StyleOperators.c editor_mcc/mcc/Syntax.c editor_mcc/mcc/UndoFunctions.c editor_mcc/mcc/extrasrc/AllocVecPooled.c editor_mcc/mcc/extrasrc/FreeVecPooled.c editor_mcc/mcc/extrasrc/GetHead.c editor_mcc/mcc/extrasrc/GetPred.c editor_mcc/mcc/extrasrc/GetSucc.c editor_mcc/mcc/extrasrc/GetTail.c editor_mcc/mcc/extrasrc/MoveList.c editor_mcc/mcc/library.c editor_mcc/mcc/vastubs.c library/build-version-api/avibe_vectors.c library/build-version-api/init.c library/build-version-api/main/Obtain.c library/build-version-api/main/Release.c library/build-version-api/main/avibe_version.c library/build-version-api/version_api_test.c library/generated/avibe_files/avibe_vectors.c library/generated/avibe_files/init.c library/generated/avibe_files/main/GetVersion.c library/generated/avibe_files/main/Obtain.c library/generated/avibe_files/main/Release.c library/header-test/avibe_vectors.c library/src/avibe_highlight.c library/src/avibe_highlight_api.c library/src/avibe_main.c library/src/avibe_symbols.c library/src/avibe_vectors.c library/src/avibe_version.c library/src/init.c library/test/avibe_library_test.c src/avibe_autosave.c src/avibe_build.c src/avibe_buildparse.c src/avibe_check.c src/avibe_debounce.c src/avibe_document.c src/avibe_editor.c src/avibe_file.c src/avibe_findall.c src/avibe_import.c src/avibe_menu.c src/avibe_prefs.c src/avibe_project.c src/avibe_projectfile.c src/avibe_projectgen.c src/avibe_regex.c src/avibe_req.c src/avibe_runner.c src/avibe_setup.c src/avibe_shell.c src/avibe_symlist.c src/avibe_syntax.c src/avibe_toolchain.c src/avibe_treeops.c src/avibe_ui_state.c src/avibe_windows.c src/avibe_wizard.c src/avibe_workspace.c src/main.c tests/buildparse_test.c tests/highlight_fuzz.c tests/highlight_test.c tests/projectfile_test.c tests/projectgen_test.c tests/regex_test.c tests/symbols_test.c tests/toolchain_test.c
OBJ := $(SRC:.c=.o)

-include Makefile.user

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) -o $@ $(OBJ) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	-$(RM) $(OBJ) $(OBJ:.o=.d) $(TARGET) $(RMFLAGS)

-include $(OBJ:.o=.d)
