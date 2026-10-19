#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include "avibe_menu.h"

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
    Object *searchItem = NULL;
    Object *searchNextItem = NULL;
    Object *replaceItem = NULL;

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
        End,
        Child, MenuObjectT("Suchen"),
            Child, searchItem = MenuitemObject,
                MUIA_Menuitem_Title, "Suchen...",
                MUIA_Menuitem_Shortcut, "F",
                MUIA_UserData, AVIBE_MENU_SEARCH,
            End,
            Child, searchNextItem = MenuitemObject,
                MUIA_Menuitem_Title, "Weitersuchen",
                MUIA_Menuitem_Shortcut, "G",
                MUIA_UserData, AVIBE_MENU_SEARCH_NEXT,
            End,
            Child, replaceItem = MenuitemObject,
                MUIA_Menuitem_Title, "Ersetzen...",
                MUIA_Menuitem_Shortcut, "H",
                MUIA_UserData, AVIBE_MENU_REPLACE,
            End,
            Child, MenuitemObject,
                MUIA_Menuitem_Title, "Suchen in Dateien...",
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
        End,
        Child, MenuObjectT("Dokumente"),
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
        End,
        Child, MenuObjectT("Projekt"),
            Child, MenuitemObject,
                MUIA_Menuitem_Title, "Projekt oeffnen...",
            End,
            Child, MenuitemObject,
                MUIA_Menuitem_Title, "Projektassistent...",
            End,
        End,
        Child, MenuObjectT("Einstellungen"),
            Child, MenuitemObject,
                MUIA_Menuitem_Title, "Editor-Einstellungen...",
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
        nextDocItem == NULL || previousDocItem == NULL || foldAllItem == NULL || unfoldAllItem == NULL || searchItem == NULL ||
        searchNextItem == NULL || replaceItem == NULL)
        return NULL;

    return menustrip;
}
