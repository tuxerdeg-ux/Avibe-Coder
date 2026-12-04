#ifndef AVIBE_MENU_H
#define AVIBE_MENU_H

#include <exec/types.h>
#include <libraries/mui.h>

#include "avibe_recent.h"

#define AVIBE_MENU_NEW       1
#define AVIBE_MENU_OPEN      2
#define AVIBE_MENU_SAVE      3
#define AVIBE_MENU_QUIT      4
#define AVIBE_MENU_UNDO      10
#define AVIBE_MENU_REDO      11
#define AVIBE_MENU_CUT       12
#define AVIBE_MENU_COPY      13
#define AVIBE_MENU_PASTE     14
#define AVIBE_MENU_SELECT_ALL 15
#define AVIBE_MENU_SHORTCUTS 17
#define AVIBE_MENU_HELP_GUIDE 18
#define AVIBE_MENU_TOGGLE_LINE_NUMBERS 16
#define AVIBE_MENU_ABOUT 27
#define AVIBE_MENU_SAVE_AS 28
#define AVIBE_MENU_TOGGLE_WHITESPACE 29
#define AVIBE_MENU_FOLD_ALL 30
#define AVIBE_MENU_UNFOLD_ALL 31
#define AVIBE_MENU_CLOSE_DOCUMENT 32
#define AVIBE_MENU_SAVE_ALL 33
#define AVIBE_MENU_NEXT_DOCUMENT 34
#define AVIBE_MENU_PREVIOUS_DOCUMENT 35
#define AVIBE_MENU_FINDALL 36
#define AVIBE_MENU_PREFS 37

/*
 * Syntax-Sprache des aktiven Dokuments (Menue Ansicht): zwoelf Eintraege mit
 * den IDs AVIBE_MENU_LANG_FIRST .. +11. Der Index im Menue ist die "Wahl" des
 * Dokuments: 0 = automatisch nach Dateiendung, sonst Sprache + 1
 * (1 = Text ohne Faerbung, 2 = C/C++, 3 = AmigaShell, 4 = ARexx, 5 = Makefile,
 * 6 = Assembler, 7 = Lua, 8 = Python, 9 = AmigaGuide, 10 = HTML, 11 = Hollywood).
 */
#define AVIBE_MENU_LANG_FIRST 400
#define AVIBE_MENU_LANG_COUNT 12

/* Editor-Komfort (Menue Bearbeiten) */
#define AVIBE_MENU_GOTO_LINE       60
#define AVIBE_MENU_FIND_NEXT       61
#define AVIBE_MENU_FIND_PREV       62
#define AVIBE_MENU_FIND_WORD       63
#define AVIBE_MENU_INDENT          64
#define AVIBE_MENU_UNINDENT        65
#define AVIBE_MENU_TOGGLE_COMMENT  66
#define AVIBE_MENU_MATCH_BRACKET   67
#define AVIBE_MENU_BOOKMARK_SET    68   /* 68..70: Lesezeichen 1..3 setzen */
#define AVIBE_MENU_BOOKMARK_GOTO   71   /* 71..73: Lesezeichen 1..3 anspringen */
#define AVIBE_MENU_PROJECT_SETTINGS 74
#define AVIBE_MENU_LOOKUP_DEF      75
#define AVIBE_MENU_LOOKUP_DOC      76
#define AVIBE_MENU_COMPLETE        77
#define AVIBE_MENU_DEBUG_GDB       78
#define AVIBE_MENU_LOAD_CRASHLOG   79
#define AVIBE_MENU_NAV_BACK        110  /* Zurueck zur vorigen Stelle (Amiga-U) */
#define AVIBE_MENU_NAV_FORWARD     111  /* Vorwaerts (Amiga-I) */
/* 80..99: Zuletzt geoeffnet, siehe avibe_recent.h */

/* Menue Projekt */
#define AVIBE_MENU_PROJECT_OPEN    46
#define AVIBE_MENU_PROJECT_CLOSE   47
#define AVIBE_MENU_PROJECT_REFRESH 48
#define AVIBE_MENU_PROJECT_WIZARD  49
#define AVIBE_MENU_BUILD           50
#define AVIBE_MENU_BUILD_CLEAN     51
#define AVIBE_MENU_BUILD_STOP      52
#define AVIBE_MENU_RUN             53
#define AVIBE_MENU_FINDPROJECT     54
#define AVIBE_MENU_TREE_NEWFILE    55
#define AVIBE_MENU_TREE_NEWDIR     56
#define AVIBE_MENU_TREE_RENAME     57
#define AVIBE_MENU_TREE_DELETE     58
#define AVIBE_MENU_PROJECT_IMPORT  59

/*
 * Erstellt die MUI-Menueleiste fuer Avibe Coder.
 * Die Rueckgabe ist ein MUI-Objekt oder NULL bei einem Fehler.
 */
Object *AvibeCreateMenuStrip(void);

#endif
