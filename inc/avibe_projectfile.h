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
    char include[AVIBE_PROJECT_FLAGSLEN];   /* importierte Projekte: zusaetzliche Include-Ordner (auch aus ausgelassenen Ordnern), durch Komma getrennt */
    char exclude[AVIBE_PROJECT_FLAGSLEN];   /* importierte Projekte: auszulassende Ordner/Dateien, durch Komma getrennt */
};

/* Groesse eines Puffers, der jede Projektdatei sicher aufnimmt. */
#define AVIBE_PROJECT_INFOTEXT  1536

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

/* TRUE fuer Namen, die die Projektsuche ueberspringt: wie AvibeProjectSkipName,
   dazu "build.log" und Sicherungskopien "*.bak". */
BOOL AvibeProjectSkipSearchName(const char *name);

/* TRUE, wenn name als Datei- oder Ordnername im Projektbaum angelegt werden
   darf: nicht leer, hoechstens 100 Zeichen, nicht "." oder "..", ohne
   Steuerzeichen, ohne ':' '/' '"' '#' '?' '*' '(' ')' '|' '%' und ohne
   Leerzeichen am Anfang oder Ende. */
BOOL AvibeProjectValidName(const char *name);

/* TRUE, wenn path innerhalb von folder liegt (folder selbst zaehlt nicht);
   ohne Beachtung der Gross-/Kleinschreibung. */
BOOL AvibeProjectIsInside(const char *path, const char *folder);

/* TRUE, wenn der relative Pfad path (mit '/') zu einem Eintrag der Liste list
   ("tests,lib/old") gehoert: gleich oder darunter, ohne Beachtung der Gross-/
   Kleinschreibung. Leerzeichen um die Eintraege zaehlen nicht. */
BOOL AvibeProjectIsExcluded(const char *path, const char *list);

/* TRUE, wenn der Ordnername name (ohne Pfad) bei einem Import als Kandidat
   zum Auslassen gilt: tests, test, example, examples, stub, stubs, build,
   doc, docs (ohne Beachtung der Gross-/Kleinschreibung). */
BOOL AvibeProjectIsExcludeCandidate(const char *name);

/* TRUE, wenn der C-Text eine Funktion main( definiert (Heuristik: "main",
   davor int oder void, danach "("; Kommentare und Strings werden nicht
   ausgewertet). */
/* Zerlegt eine Liste "a,b/c" in einzelne Eintraege (ohne Leerzeichen an den
   Enden, ohne '/' am Ende, ohne leere Eintraege) in out[max][entrySize].
   Rueckgabe: Anzahl; zu lange Eintraege entfallen. */
ULONG AvibeProjectSplitList(const char *list, char *out, ULONG entrySize,
                            ULONG max);

BOOL AvibeProjectHasMain(const char *text, ULONG length);

/* Uebergeordneter Pfad: "Work:a/b" -> "Work:a", "Work:a" -> "Work:". */
void AvibeProjectParentPath(char *out, ULONG size, const char *path);

/* Letzter Teil eines Pfades ("Work:a/b" -> "b"). */
const char *AvibeProjectBaseName(const char *path);

/* Pfad aus Ordner und Name zusammensetzen (Amiga-Regeln: nach ':' und '/'
   kein weiterer '/'). Rueckgabe: FALSE, wenn out zu klein ist. */
BOOL AvibeProjectJoinPath(char *out, ULONG size, const char *dir,
                          const char *name);

/* Anzeigename des Ordners: letzter Teil des Pfads ("Work:Code/Avibe" ->
   "Avibe", "Work:" -> "Work"). */
void AvibeProjectFolderName(char *out, ULONG size, const char *dir);

#endif /* AVIBE_PROJECTFILE_H */
