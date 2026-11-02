#ifndef AVIBE_EDITCMD_H
#define AVIBE_EDITCMD_H

/*
 * Editor-Komfort ueber die oeffentlichen Methoden von AvibeEditor.mcc:
 * Gehe zu Zeile, Weitersuchen (mit Umbruch), Wort unter dem Cursor,
 * Ein-/Ausruecken und Kommentieren ganzer Zeilen, Klammerpaar, Lesezeichen.
 */

#include <exec/types.h>
#include <libraries/mui.h>

/* Anzahl Zeilen des Dokuments. */
ULONG AvibeEditLineCount(Object *editor);

/* Cursor in Zeile line (1-basiert, wird begrenzt) setzen. */
void AvibeEditGotoLine(Object *editor, ULONG line);

/* Cursorzeile (1-basiert) und Spalte (1-basiert). */
ULONG AvibeEditCursorLine(Object *editor);

/* Naechster/vorheriger Treffer ab dem Cursor, am Dateiende bzw. -anfang
   wird umgebrochen. TRUE, wenn gefunden (der Treffer ist markiert). */
BOOL AvibeEditFind(Object *editor, CONST_STRPTR text, BOOL backwards,
                   BOOL caseSensitive);

/* Wort (Buchstaben, Ziffern, _) am oder direkt vor dem Cursor.
   FALSE, wenn keins da ist. */
BOOL AvibeEditWordAtCursor(Object *editor, char *out, ULONG size);

/* Buchstaben/Ziffern/_ unmittelbar links vom Cursor (Anfang eines Worts). */
BOOL AvibeEditPrefixAtCursor(Object *editor, char *out, ULONG size);

/* Text an der Cursorposition einfuegen. */
void AvibeEditInsertText(Object *editor, CONST_STRPTR text);

/* Zeilen der Auswahl (ohne Auswahl: die Cursorzeile) um einen Tabulator
   ein- oder ausruecken. */
BOOL AvibeEditIndent(Object *editor, BOOL unindent);

/* Auswahl auskommentieren bzw. die Kommentare entfernen, wenn alle
   nichtleeren Zeilen schon kommentiert sind. language: AVIBE_LANG_xxx.
   FALSE, wenn die Sprache keinen Zeilenkommentar kennt. */
BOOL AvibeEditToggleComment(Object *editor, ULONG language);

/* Kommentarzeichen einer Sprache oder NULL. */
CONST_STRPTR AvibeEditCommentPrefix(ULONG language);

/* Klammerpaar am Cursor einrahmen (nur bei geaenderter Cursorposition
   aufrufen); jumpTo springt stattdessen zum Partner. */
void AvibeEditUpdateBrackets(Object *editor);
BOOL AvibeEditJumpToBracket(Object *editor);

/* Lesezeichen 1..3 setzen bzw. anspringen (Dokument-eigen). */
void AvibeEditSetBookmark(Object *editor, ULONG number);
void AvibeEditGotoBookmark(Object *editor, ULONG number);

#endif
