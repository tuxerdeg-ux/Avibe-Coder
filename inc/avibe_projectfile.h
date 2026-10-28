#ifndef AVIBE_PROJECTFILE_H
#define AVIBE_PROJECTFILE_H

/*
 * Reine Hilfsfunktionen des Projektbaums (ohne Amiga-Aufrufe, deshalb auf dem
 * Entwicklungsrechner testbar: tests/projectfile_test.c).
 *
 * Eine Projektdatei heisst "Avibe.project" und liegt im Projektordner. Sie ist
 * eine Textdatei mit Zeilen "schluessel=wert":
 *   name=Anzeigename des Projekts
 *   make=Befehl zum Bauen (z. B. "make"); wird spaeter vom Build benutzt
 *   type=leer|shell|mui|lib   Vorlage des Projektassistenten
 *   target=Name des Programms (bzw. der Bibliothek) fuer das erzeugte Makefile
 *   cflags=zusaetzliche Compiler-Optionen, ldflags=zusaetzliche Linker-Optionen
 * Unbekannte Zeilen werden beim Lesen ignoriert.
 */

#include <exec/types.h>

#define AVIBE_PROJECT_FILE      "Avibe.project"
#define AVIBE_PROJECT_NAMELEN   64
#define AVIBE_PROJECT_MAKELEN   160
#define AVIBE_PROJECT_TYPELEN   16
#define AVIBE_PROJECT_TARGETLEN 64
#define AVIBE_PROJECT_FLAGSLEN  160

struct AvibeProjectInfo
{
    char name[AVIBE_PROJECT_NAMELEN];
    char make[AVIBE_PROJECT_MAKELEN];
    char type[AVIBE_PROJECT_TYPELEN];       /* leer = kein Assistentenprojekt */
    char target[AVIBE_PROJECT_TARGETLEN];
    char cflags[AVIBE_PROJECT_FLAGSLEN];
    char ldflags[AVIBE_PROJECT_FLAGSLEN];
    char compiler[AVIBE_PROJECT_TARGETLEN]; /* leer = globale Einstellung */
    char stdflags[AVIBE_PROJECT_FLAGSLEN];  /* leer = globale Einstellung */
};

/* Groesse eines Puffers, der jede Projektdatei sicher aufnimmt. */
#define AVIBE_PROJECT_INFOTEXT  1024

/* Eine Zeile Text: Steuerzeichen entfernen, auf size-1 Zeichen kuerzen. */
void AvibeProjectCleanText(char *dest, ULONG size, const char *source);

/* Inhalt einer Projektdatei lesen (info wird vorher geleert). */
void AvibeProjectInfoParse(struct AvibeProjectInfo *info, const char *text,
                           ULONG length);

/* Inhalt einer Projektdatei erzeugen; Rueckgabe: Laenge ohne Endnull. */
ULONG AvibeProjectInfoFormat(const struct AvibeProjectInfo *info, char *out,
                             ULONG size);

/* Sortierung im Baum: Ordner vor Dateien, dann ohne Beachtung der Gross-/
   Kleinschreibung. Ergebnis wie strcmp. */
int AvibeProjectNameCompare(const char *a, BOOL aIsDir, const char *b,
                            BOOL bIsDir);

/* TRUE fuer Namen, die der Baum nicht zeigt (Icon-Dateien "*.info" und Build-Zwischendateien "*.o", "*.d"). */
BOOL AvibeProjectSkipName(const char *name);

/* Pfad aus Ordner und Name zusammensetzen (Amiga-Regeln: nach ':' und '/'
   kein weiterer '/'). Rueckgabe: FALSE, wenn out zu klein ist. */
BOOL AvibeProjectJoinPath(char *out, ULONG size, const char *dir,
                          const char *name);

/* Anzeigename des Ordners: letzter Teil des Pfads ("Work:Code/Avibe" ->
   "Avibe", "Work:" -> "Work"). */
void AvibeProjectFolderName(char *out, ULONG size, const char *dir);

#endif /* AVIBE_PROJECTFILE_H */
