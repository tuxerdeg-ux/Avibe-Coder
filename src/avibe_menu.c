#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include "avibe_menu.h"

/* Trennlinie im Menue (steht sonst in libraries/gadtools.h). */
#ifndef NM_BARLABEL
#define NM_BARLABEL ((STRPTR)-1)
#endif

Object *AvibeCreateMenuStrip(void)
{
    Object *menustrip = NULL;
    Object *newItem = NULL;
    Object *openItem = NULL;
    Object *saveItem = NULL;
    Object *saveAsItem = NULL;
    Object *saveAllItem = NULL;
    Object *closeItem = NULL;
    Object *nextDocItem = NULL;
    Object *previousDocItem = NULL;
    Object *quitItem = NULL;
    Object *undoItem = NULL;
    Object *redoItem = NULL;
    Object *cutItem = NULL;
    Object *copyItem = NULL;
    Object *pasteItem = NULL;
    Object *selectAllItem = NULL;
    Object *lineNumbersItem = NULL;
    Object *whitespaceItem = NULL;
    Object *foldAllItem = NULL;
    Object *unfoldAllItem = NULL;

    menustrip = MenustripObject,
        Child, MenuObjectT("Datei"),
            Child, newItem = MenuitemObject,
                MUIA_Menuitem_Title, "Neu",
                MUIA_Menuitem_Shortcut, "N",
                MUIA_UserData, AVIBE_MENU_NEW,
            End,
            Child, openItem = MenuitemObject,
                MUIA_Menuitem_Title, "Oeffnen...",
                MUIA_Menuitem_Shortcut, "O",
                MUIA_UserData, AVIBE_MENU_OPEN,
            End,
            Child, saveItem = MenuitemObject,
                MUIA_Menuitem_Title, "Speichern",
                MUIA_Menuitem_Shortcut, "S",
                MUIA_UserData, AVIBE_MENU_SAVE,
            End,
            Child, saveAsItem = MenuitemObject,
                MUIA_Menuitem_Title, "Speichern unter...",
                MUIA_Menuitem_Shortcut, "A",
                MUIA_UserData, AVIBE_MENU_SAVE_AS,
            End,
            Child, saveAllItem = MenuitemObject,
                MUIA_Menuitem_Title, "Alle speichern",
                MUIA_UserData, AVIBE_MENU_SAVE_ALL,
            End,
            Child, closeItem = MenuitemObject,
                MUIA_Menuitem_Title, "Dokument schliessen",
                MUIA_Menuitem_Shortcut, "W",
                MUIA_UserData, AVIBE_MENU_CLOSE_DOCUMENT,
            End,
            Child, quitItem = MenuitemObject,
                MUIA_Menuitem_Title, "Beenden",
                MUIA_Menuitem_Shortcut, "Q",
                MUIA_UserData, AVIBE_MENU_QUIT,
            End,
        End,
        Child, MenuObjectT("Bearbeiten"),
            Child, undoItem = MenuitemObject,
                MUIA_Menuitem_Title, "Rueckgaengig",
                MUIA_Menuitem_Shortcut, "Z",
                MUIA_UserData, AVIBE_MENU_UNDO,
            End,
            Child, redoItem = MenuitemObject,
                MUIA_Menuitem_Title, "Wiederholen",
                MUIA_Menuitem_Shortcut, "Y",
                MUIA_UserData, AVIBE_MENU_REDO,
            End,
            Child, cutItem = MenuitemObject,
                MUIA_Menuitem_Title, "Ausschneiden",
                MUIA_Menuitem_Shortcut, "X",
                MUIA_UserData, AVIBE_MENU_CUT,
            End,
            Child, copyItem = MenuitemObject,
                MUIA_Menuitem_Title, "Kopieren",
                MUIA_Menuitem_Shortcut, "C",
                MUIA_UserData, AVIBE_MENU_COPY,
            End,
            Child, pasteItem = MenuitemObject,
                MUIA_Menuitem_Title, "Einfuegen",
                MUIA_Menuitem_Shortcut, "V",
                MUIA_UserData, AVIBE_MENU_PASTE,
            End,
            Child, selectAllItem = MenuitemObject,
                MUIA_Menuitem_Title, "Alles markieren",
                MUIA_Menuitem_Shortcut, "M",
                MUIA_UserData, AVIBE_MENU_SELECT_ALL,
            End,
            Child, MenuitemObject,
                MUIA_Menuitem_Title, NM_BARLABEL,
            End,
            Child, MenuitemObject,
                MUIA_Menuitem_Title, "Suchen und Ersetzen...",
                MUIA_Menuitem_Shortcut, "F",
                MUIA_UserData, AVIBE_MENU_FINDALL,
            End,
        End,
        Child, MenuObjectT("Ansicht"),
            Child, lineNumbersItem = MenuitemObject,
                MUIA_Menuitem_Title, "Zeilennummern",
                MUIA_Menuitem_Checkit, TRUE,
                MUIA_Menuitem_Toggle, TRUE,
                MUIA_Menuitem_Checked, FALSE,
                MUIA_UserData, AVIBE_MENU_TOGGLE_LINE_NUMBERS,
            End,
            Child, whitespaceItem = MenuitemObject,
                MUIA_Menuitem_Title, "Leerzeichen und Tabs anzeigen",
                MUIA_Menuitem_Checkit, TRUE,
                MUIA_Menuitem_Toggle, TRUE,
                MUIA_Menuitem_Checked, FALSE,
                MUIA_UserData, AVIBE_MENU_TOGGLE_WHITESPACE,
            End,
            Child, foldAllItem = MenuitemObject,
                MUIA_Menuitem_Title, "Alles einklappen",
                MUIA_UserData, AVIBE_MENU_FOLD_ALL,
            End,
            Child, unfoldAllItem = MenuitemObject,
                MUIA_Menuitem_Title, "Alles ausklappen",
                MUIA_UserData, AVIBE_MENU_UNFOLD_ALL,
            End,
            Child, MenuitemObject,
                MUIA_Menuitem_Title, NM_BARLABEL,
            End,
            Child, nextDocItem = MenuitemObject,
                MUIA_Menuitem_Title, "Naechstes Dokument",
                MUIA_Menuitem_Shortcut, ".",
                MUIA_UserData, AVIBE_MENU_NEXT_DOCUMENT,
            End,
            Child, previousDocItem = MenuitemObject,
                MUIA_Menuitem_Title, "Vorheriges Dokument",
                MUIA_Menuitem_Shortcut, ",",
                MUIA_UserData, AVIBE_MENU_PREVIOUS_DOCUMENT,
            End,
            Child, MenuitemObject,
                MUIA_Menuitem_Title, NM_BARLABEL,
            End,
            Child, MenuitemObject,
                MUIA_Menuitem_Title, "Syntax-Sprache",
                Child, MenuitemObject,
                    MUIA_Menuitem_Title, "Automatisch (nach Dateiendung)",
                    MUIA_Menuitem_Checkit, TRUE,
                    MUIA_Menuitem_Exclude, 0xFE,
                    MUIA_Menuitem_Checked, TRUE,
                    MUIA_UserData, AVIBE_MENU_LANG_FIRST + 0,
                End,
                Child, MenuitemObject,
                    MUIA_Menuitem_Title, "Text (keine Faerbung)",
                    MUIA_Menuitem_Checkit, TRUE,
                    MUIA_Menuitem_Exclude, 0xFD,
                    MUIA_Menuitem_Checked, FALSE,
                    MUIA_UserData, AVIBE_MENU_LANG_FIRST + 1,
                End,
                Child, MenuitemObject,
                    MUIA_Menuitem_Title, "C / C++",
                    MUIA_Menuitem_Checkit, TRUE,
                    MUIA_Menuitem_Exclude, 0xFB,
                    MUIA_Menuitem_Checked, FALSE,
                    MUIA_UserData, AVIBE_MENU_LANG_FIRST + 2,
                End,
                Child, MenuitemObject,
                    MUIA_Menuitem_Title, "AmigaShell",
                    MUIA_Menuitem_Checkit, TRUE,
                    MUIA_Menuitem_Exclude, 0xF7,
                    MUIA_Menuitem_Checked, FALSE,
                    MUIA_UserData, AVIBE_MENU_LANG_FIRST + 3,
                End,
                Child, MenuitemObject,
                    MUIA_Menuitem_Title, "ARexx",
                    MUIA_Menuitem_Checkit, TRUE,
                    MUIA_Menuitem_Exclude, 0xEF,
                    MUIA_Menuitem_Checked, FALSE,
                    MUIA_UserData, AVIBE_MENU_LANG_FIRST + 4,
                End,
                Child, MenuitemObject,
                    MUIA_Menuitem_Title, "Makefile",
                    MUIA_Menuitem_Checkit, TRUE,
                    MUIA_Menuitem_Exclude, 0xDF,
                    MUIA_Menuitem_Checked, FALSE,
                    MUIA_UserData, AVIBE_MENU_LANG_FIRST + 5,
                End,
                Child, MenuitemObject,
                    MUIA_Menuitem_Title, "Assembler",
                    MUIA_Menuitem_Checkit, TRUE,
                    MUIA_Menuitem_Exclude, 0xBF,
                    MUIA_Menuitem_Checked, FALSE,
                    MUIA_UserData, AVIBE_MENU_LANG_FIRST + 6,
                End,
                Child, MenuitemObject,
                    MUIA_Menuitem_Title, "Lua",
                    MUIA_Menuitem_Checkit, TRUE,
                    MUIA_Menuitem_Exclude, 0x7F,
                    MUIA_Menuitem_Checked, FALSE,
                    MUIA_UserData, AVIBE_MENU_LANG_FIRST + 7,
                End,
            End,
        End,
        Child, MenuObjectT("Projekt"),
            Child, MenuitemObject,
                MUIA_Menuitem_Title, "Projekt oeffnen...",
                MUIA_UserData, AVIBE_MENU_PROJECT_OPEN,
            End,
            Child, MenuitemObject,
                MUIA_Menuitem_Title, "Projekt schliessen",
                MUIA_UserData, AVIBE_MENU_PROJECT_CLOSE,
            End,
            Child, MenuitemObject,
                MUIA_Menuitem_Title, "Projektbaum aktualisieren",
                MUIA_UserData, AVIBE_MENU_PROJECT_REFRESH,
            End,
            Child, MenuitemObject,
                MUIA_Menuitem_Title, NM_BARLABEL,
            End,
            Child, MenuitemObject,
                MUIA_Menuitem_Title, "Neues Projekt...",
                MUIA_UserData, AVIBE_MENU_PROJECT_WIZARD,
            End,
        End,
        Child, MenuObjectT("Einstellungen"),
            Child, MenuitemObject,
                MUIA_Menuitem_Title, "Einstellungen...",
                MUIA_UserData, AVIBE_MENU_PREFS,
            End,
        End,
        Child, MenuObjectT("Hilfe"),
            Child, MenuitemObject,
                MUIA_Menuitem_Title, "Ueber Avibe Coder...",
                MUIA_UserData, AVIBE_MENU_ABOUT,
            End,
        End,
    End;

    if (menustrip == NULL || newItem == NULL || openItem == NULL ||
        saveItem == NULL || saveAsItem == NULL || quitItem == NULL ||
        undoItem == NULL ||
        redoItem == NULL || cutItem == NULL || copyItem == NULL ||
        pasteItem == NULL || selectAllItem == NULL ||
        lineNumbersItem == NULL || whitespaceItem == NULL || saveAllItem == NULL || closeItem == NULL ||
        nextDocItem == NULL || previousDocItem == NULL || foldAllItem == NULL || unfoldAllItem == NULL)
        return NULL;

    return menustrip;
}
