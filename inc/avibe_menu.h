#ifndef AVIBE_MENU_H
#define AVIBE_MENU_H

#include <exec/types.h>
#include <libraries/mui.h>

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
#define AVIBE_MENU_TOGGLE_LINE_NUMBERS 16
#define AVIBE_MENU_SEARCH 20
#define AVIBE_MENU_SEARCH_NEXT 21
#define AVIBE_MENU_REPLACE 22
#define AVIBE_MENU_SEARCH_ACTION 23
#define AVIBE_MENU_REPLACE_ACTION 24
#define AVIBE_MENU_CLOSE_SEARCH 25
#define AVIBE_MENU_EDITOR_CHANGED 26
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

/*
 * Erstellt die MUI-Menueleiste fuer Avibe Coder.
 * Die Rueckgabe ist ein MUI-Objekt oder NULL bei einem Fehler.
 */
Object *AvibeCreateMenuStrip(void);

#endif
