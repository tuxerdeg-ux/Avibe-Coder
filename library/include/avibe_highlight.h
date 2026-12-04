#ifndef AVIBE_HIGHLIGHT_H
#define AVIBE_HIGHLIGHT_H

/*
 * avibe.library - Syntax-Highlighting (oeffentliche Schnittstelle)
 * Copyright 2026 Christian Foltin
 *
 * Der Tokenizer arbeitet zeilenweise. Block-Kommentare, lange Strings und
 * Fortsetzungszeilen werden ueber einen Zustand (ULONG) von Zeile zu Zeile
 * weitergegeben: Die erste Zeile eines Textes beginnt mit Zustand 0, jede
 * weitere Zeile mit dem Rueckgabewert der vorigen. Aendert sich der
 * Endzustand einer Zeile nicht, bleiben die folgenden Zeilen unveraendert
 * (darauf beruht das schnelle Nachfaerben nach einer Eingabe).
 *
 * Text ist ISO Latin1. Der Zeilenumbruch gehoert nicht zur Zeile; ein
 * angehaengtes LF oder CR wird aber ignoriert.
 */

#ifndef EXEC_TYPES_H
#include <exec/types.h>
#endif

/* Sprachen */
#define AVIBE_LANG_NONE     0   /* Text, keine Faerbung */
#define AVIBE_LANG_C        1   /* C und C++ */
#define AVIBE_LANG_SHELL    2   /* AmigaShell-Skripte */
#define AVIBE_LANG_REXX     3   /* ARexx */
#define AVIBE_LANG_MAKE     4   /* Makefile */
#define AVIBE_LANG_ASM      5   /* Assembler (68k und PowerPC) */
#define AVIBE_LANG_LUA      6   /* Lua */
#define AVIBE_LANG_PYTHON   7   /* Python 2.5 */
#define AVIBE_LANG_GUIDE    8   /* AmigaGuide */
#define AVIBE_LANG_HTML     9   /* HTML (auch XML) */
#define AVIBE_LANG_HOLLYWOOD 10 /* Hollywood (.hws) */
#define AVIBE_LANG_COUNT    11

/* Tokenarten */
#define AVIBE_TOK_NORMAL    0   /* wird nie geliefert */
#define AVIBE_TOK_KEYWORD   1   /* Schluesselwort, Anweisung, Direktive */
#define AVIBE_TOK_TYPE      2   /* Typ, Register */
#define AVIBE_TOK_NUMBER    3
#define AVIBE_TOK_STRING    4   /* Zeichenketten und Zeichen */
#define AVIBE_TOK_COMMENT   5
#define AVIBE_TOK_PREPROC   6   /* Praeprozessor, Punktbefehle */
#define AVIBE_TOK_FUNCTION  7   /* Funktions-/Befehlsname */
#define AVIBE_TOK_VARIABLE  8
#define AVIBE_TOK_LABEL     9   /* Sprungmarke, Make-Ziel */
#define AVIBE_TOK_CONSTANT  10  /* NULL, true, MAKROS_IN_GROSS */
#define AVIBE_TOK_COUNT     11

/* Ein gefaerbter Bereich einer Zeile (Byte-Offsets). */
struct AvibeToken
{
    ULONG start;    /* Offset des ersten Zeichens */
    ULONG length;   /* Laenge in Bytes */
    ULONG type;     /* AVIBE_TOK_xxx */
};

/* Zustand am Anfang eines Textes. */
#define AVIBE_HL_STATE_START 0

/*
 * Die Kernfunktionen (von der Bibliothek und von Tests direkt benutzt):
 *
 * AvibeHighlightLine:
 *   Zerlegt eine Zeile in gefaerbte Bereiche. Normaler Text wird nicht
 *   geliefert; benachbarte Bereiche gleicher Art sind zusammengefasst.
 *   *count erhaelt die Anzahl gelieferter Bereiche (hoechstens maxTokens;
 *   was nicht mehr hineinpasst, bleibt ungefaerbt). tokens darf NULL sein,
 *   wenn nur der Endzustand gebraucht wird. Rueckgabe: Zustand fuer die
 *   naechste Zeile.
 *
 * AvibeHighlightLanguageFromName:
 *   Sprache nach Dateiname (Endung, Sonderfaelle wie "Makefile"); der
 *   Name darf einen Pfad enthalten. Unbekannt: AVIBE_LANG_NONE.
 *
 * AvibeHighlightLanguageName:
 *   Anzeigename einer Sprache ("C/C++", "ARexx", ...).
 */
ULONG AvibeHighlightLine(ULONG lang, CONST_STRPTR text, ULONG length,
                         ULONG state, struct AvibeToken *tokens,
                         ULONG maxTokens, ULONG *count);
ULONG AvibeHighlightLanguageFromName(CONST_STRPTR name);
CONST_STRPTR AvibeHighlightLanguageName(ULONG lang);

#endif /* AVIBE_HIGHLIGHT_H */
