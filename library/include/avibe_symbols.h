#ifndef AVIBE_SYMBOLS_H
#define AVIBE_SYMBOLS_H

/*
 * avibe.library - Symbolsuche (oeffentliche Schnittstelle)
 * Copyright 2026 Christian Foltin
 *
 * AvibeScanSymbols durchsucht einen Text und liefert drei Arten von
 * Eintraegen in der Reihenfolge ihres Auftretens:
 *
 *   AVIBE_SYM_FUNCTION  Funktionsdefinitionen (C), Sprungmarken und
 *                       Prozeduren (AmigaShell lab, ARexx, Assembler),
 *                       Ziele (Makefile), function (Lua)
 *   AVIBE_SYM_STRING    Zeichenketten (Inhalt ohne Anfuehrungszeichen)
 *   AVIBE_SYM_SYMBOL    Makros (#define), struct/union/enum-Namen,
 *                       typedef-Namen, Variablen (Makefile), alias/set/
 *                       setenv (Shell), equ/macro (Assembler), globale
 *                       Zuweisungen (Lua)
 *
 * Text ist ISO Latin1; Zeilen enden mit LF (ein CR davor wird ignoriert).
 */

#ifndef EXEC_TYPES_H
#include <exec/types.h>
#endif

#define AVIBE_SYM_FUNCTION  1
#define AVIBE_SYM_STRING    2
#define AVIBE_SYM_SYMBOL    3

#define AVIBE_SYM_NAMELEN   64      /* inklusive Endnull; laengere Namen werden gekuerzt */

struct AvibeSymbol
{
    ULONG kind;                     /* AVIBE_SYM_xxx */
    ULONG line;                     /* Zeilennummer, ab 1 */
    ULONG column;                   /* Byte-Offset des Namens in der Zeile, ab 0 */
    ULONG length;                   /* wirkliche Laenge des Namens in Bytes */
    char  name[AVIBE_SYM_NAMELEN];  /* Name bzw. Inhalt, mit Endnull */
};

/*
 * AvibeScanSymbols:
 *   Schreibt hoechstens max Eintraege nach out (out darf NULL sein, wenn
 *   nur gezaehlt werden soll). *count erhaelt die Zahl der geschriebenen
 *   Eintraege (count darf NULL sein). Rueckgabe: Gesamtzahl der Fundstellen,
 *   auch derer, die nicht mehr in out passten.
 *   AVIBE_LANG_NONE und unbekannte Sprachen liefern 0.
 */
ULONG AvibeScanSymbols(ULONG lang, CONST_STRPTR text, ULONG length,
                       struct AvibeSymbol *out, ULONG max, ULONG *count);

#endif /* AVIBE_SYMBOLS_H */
