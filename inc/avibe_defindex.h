#ifndef AVIBE_DEFINDEX_H
#define AVIBE_DEFINDEX_H

/*
 * Namensverzeichnis fuer "Definition nachschlagen" und Code-Vervollstaendigung
 * (reine Funktionen ohne Amiga-Aufrufe, getestet: tests/defindex_test.c).
 *
 * Gelesen werden C-Quelltexte und Header (ISO Latin1): #define-Makros,
 * struct/union/enum-Namen, typedef-Namen, Funktionsdefinitionen und
 * Prototypen sowie Schnittstellen-Methoden der Form "(*Name)(" in
 * Strukturen (AmigaOS-4-Interfaces). Mit AvibeDefIndexScanDoc werden
 * AutoDoc-Dateien gelesen (Kopfzeilen "lib/Name  lib/Name").
 */

#include <exec/types.h>

#define AVIBE_DEF_NAMELEN 64   /* inklusive Endnull */

#define AVIBE_DEF_MACRO    1
#define AVIBE_DEF_TYPE     2   /* struct, union, enum, typedef */
#define AVIBE_DEF_FUNCTION 3   /* Funktion, Prototyp, Interface-Methode */
#define AVIBE_DEF_DOC      4   /* AutoDoc-Eintrag */

struct AvibeDefEntry
{
    struct AvibeDefEntry *next;   /* naechster Eintrag im selben Bucket */
    ULONG file;                   /* Index in die Dateiliste */
    ULONG line;                   /* ab 1 */
    UWORD kind;
    char name[AVIBE_DEF_NAMELEN];
};

#define AVIBE_DEF_BUCKETS 8192
#define AVIBE_DEF_BLOCK   2048

struct AvibeDefBlock;

struct AvibeDefIndex
{
    struct AvibeDefEntry *bucket[AVIBE_DEF_BUCKETS];
    struct AvibeDefBlock *blocks;
    ULONG used;                   /* belegte Eintraege im ersten Block */
    char **files;
    ULONG fileCount;
    ULONG fileCap;
    ULONG entryCount;
};

void AvibeDefIndexInit(struct AvibeDefIndex *idx);
void AvibeDefIndexFree(struct AvibeDefIndex *idx);

/* Datei in die Liste aufnehmen (der Pfad wird kopiert); Rueckgabe: Index
   oder (ULONG)-1. */
ULONG AvibeDefIndexAddFile(struct AvibeDefIndex *idx, const char *path);
const char *AvibeDefIndexFilePath(const struct AvibeDefIndex *idx, ULONG file);

/* Quelltext oder Header lesen. */
void AvibeDefIndexScan(struct AvibeDefIndex *idx, ULONG file,
                       const char *text, ULONG length);

/* AutoDoc-Text lesen. */
void AvibeDefIndexScanDoc(struct AvibeDefIndex *idx, ULONG file,
                          const char *text, ULONG length);

/* Alle Woerter (Bezeichner ab minLen Zeichen) eines Textes aufnehmen, je Name
   einmal, hoechstens maxWords neue (fuer die Vervollstaendigung). */
void AvibeDefIndexAddWords(struct AvibeDefIndex *idx, ULONG file, const char *text,
                           ULONG length, ULONG minLen, ULONG maxWords);

/* Alle Eintraege zu name (in der Reihenfolge des Einlesens). Rueckgabe:
   Anzahl in out (hoechstens max). */
ULONG AvibeDefIndexFind(const struct AvibeDefIndex *idx, const char *name,
                        const struct AvibeDefEntry **out, ULONG max);

/* Namen mit dem Anfang prefix (Gross-/Kleinschreibung beachtet), sortiert,
   ohne Doppelte; ohne die Namen vom Typ AVIBE_DEF_DOC. Rueckgabe: Anzahl. */
ULONG AvibeDefIndexComplete(const struct AvibeDefIndex *idx, const char *prefix,
                            char names[][AVIBE_DEF_NAMELEN], ULONG max);

#endif
