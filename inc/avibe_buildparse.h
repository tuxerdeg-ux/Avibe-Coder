#ifndef AVIBE_BUILDPARSE_H
#define AVIBE_BUILDPARSE_H

/*
 * Zeilen der Compiler-/Make-Ausgabe auswerten (ohne Amiga-Aufrufe, deshalb auf
 * dem Entwicklungsrechner testbar: tests/buildparse_test.c).
 *
 * Erkannt wird das GCC-Format "datei:zeile:spalte: error|warning|note: text"
 * (Spalte kann fehlen). Amiga-Pfade mit Laufwerk ("Work:Code/main.c:12: ...")
 * funktionieren, weil nur ":<Ziffern>:" als Trenner gilt.
 */

#include <exec/types.h>

#define AVIBE_BUILD_FILELEN 256

#define AVIBE_BUILD_PLAIN    0   /* normale Zeile */
#define AVIBE_BUILD_NOTE     1   /* Hinweis ("note:") */
#define AVIBE_BUILD_WARNING  2
#define AVIBE_BUILD_ERROR    3   /* auch Linker- und make-Fehler */

struct AvibeBuildMessage
{
    ULONG kind;                         /* AVIBE_BUILD_* */
    BOOL hasLocation;                   /* file/line gueltig */
    char file[AVIBE_BUILD_FILELEN];
    ULONG line;                         /* ab 1 */
    ULONG column;                       /* ab 1, 0 = unbekannt */
    char message[200];                  /* Text nach "error:"/"warning:" (bzw. die ganze Zeile) */
};

/* Eine Zeile (ohne Zeilenende) auswerten. Rueckgabe: kind. */
ULONG AvibeBuildParseLine(const char *text, struct AvibeBuildMessage *out);

/* Datei der Meldung zu einem vollen Pfad machen (relativ zum Projektordner;
   "./" entfaellt, absolute Amiga-Pfade bleiben). FALSE bei zu kleinem out. */
BOOL AvibeBuildResolvePath(char *out, ULONG size, const char *projectDir,
                           const char *file);

#endif /* AVIBE_BUILDPARSE_H */
