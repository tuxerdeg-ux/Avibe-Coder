#ifndef AVIBE_PROJECTGEN_H
#define AVIBE_PROJECTGEN_H

/*
 * Erzeugt die Dateiinhalte des Projektassistenten (ohne Amiga-Aufrufe, deshalb
 * auf dem Entwicklungsrechner testbar: tests/projectgen_test.c).
 *
 * Vorlagen:
 *   leer   nur Avibe.project, src/ und inc/
 *   shell  C-Programm fuer die Shell (src/main.c)
 *   mui    MUI-Anwendung mit einem Fenster (src/main.c)
 *   lib    statische Bibliothek (src/<ziel>.c, inc/<ziel>.h, lib<ziel>.a)
 *
 * Das Makefile wird aus den Quelldateien in src/ erzeugt. Es beginnt mit der
 * Kennzeile AVIBE_GEN_MARKER; nur Makefiles mit dieser Zeile werden vom
 * Assistenten neu geschrieben, ein von Hand gepflegtes bleibt unberuehrt.
 */

#include <exec/types.h>
#include "avibe_projectfile.h"
#include "avibe_toolchain.h"

#define AVIBE_TEMPLATE_EMPTY    0
#define AVIBE_TEMPLATE_SHELL    1
#define AVIBE_TEMPLATE_MUI      2
#define AVIBE_TEMPLATE_LIB      3
#define AVIBE_TEMPLATE_AMILIB   4
#define AVIBE_TEMPLATE_COUNT    5

#define AVIBE_GEN_MARKER "AUTOMATISCH ERZEUGT"
#define AVIBE_GEN_MAKEFILE "Makefile"
#define AVIBE_GEN_MAKEFILE_USER "Makefile.user"

/* Anzeigenamen fuer die Auswahl im Assistenten (NULL-terminiert). */
extern const char *const AvibeTemplateNames[AVIBE_TEMPLATE_COUNT + 1];

/* Schluessel fuer Avibe.project ("leer", "shell", "mui", "lib", "amilib") und zurueck
   (unbekannt -> -1). */
const char *AvibeTemplateKey(ULONG type);
LONG AvibeTemplateFromKey(const char *key);

/* Aus einem Projektnamen einen sicheren Zielnamen machen (Buchstaben, Ziffern
   und '_'; Leerzeichen und '-' werden '_'; nie leer, nie mit Ziffer am
   Anfang). */
void AvibeGenTargetName(char *out, ULONG size, const char *name);

/* Compiler, Standardoptionen und SDK-Pfade kommen aus der globalen toolchain
   (NULL = Standardwerte); compiler=/stdflags= aus info ueberschreiben sie. */
/* Makefile aus der Liste der Quelldateien (relativ, z. B. "src/main.c")
   erzeugen. Rueckgabe: Laenge ohne Endnull, 0 wenn out zu klein ist. */
ULONG AvibeGenMakefile(const struct AvibeProjectInfo *info,
                       const struct AvibeToolchain *toolchain,
                       const char *const *sources, ULONG count, char *out,
                       ULONG size);

/* Projekttyp fuer importierte Ordner (kein Vorlagentyp): Quellen liegen
   beliebig im Ordner, das Makefile sammelt alle *.c rekursiv. */
#define AVIBE_TYPE_IMPORT "import"

/* Wie AvibeGenMakefile, zusaetzlich mit Include-Ordnern (relativ zum
   Projektordner, z. B. "." oder "lib/inc"); jeder wird als -I<ordner> in
   CFLAGS eingetragen. */
ULONG AvibeGenMakefileEx(const struct AvibeProjectInfo *info,
                         const struct AvibeToolchain *toolchain,
                         const char *const *sources, ULONG count,
                         const char *const *incDirs, ULONG incCount,
                         char *out, ULONG size);

/* TRUE, wenn name eine C-Quelldatei ist (*.c, mindestens ein Zeichen davor). */
BOOL AvibeGenIsCSource(const char *name);

/* TRUE, wenn name eine Header-Datei ist (*.h). */
BOOL AvibeGenIsHeader(const char *name);

/* TRUE, wenn ein relativer Pfad ohne Aerger in ein Makefile passt (keine
   Leerzeichen, Steuerzeichen und die Zeichen $ # : ; = % \ " ' ( ) * ? | < >
   & ~ ` !). Solche Dateien und Ordner werden beim Import uebersprungen. */
BOOL AvibeGenSafeMakePath(const char *path);

/*
 * Pfad des gebauten Programms: <dir>/<Zielname> (Ziel aus Avibe.project, sonst
 * aus dem Projektnamen, wie im erzeugten Makefile). FALSE bei Bibliotheken
 * (type=lib: nichts zum Starten) oder wenn der Pfad nicht passt.
 */
BOOL AvibeGenProgramPath(const struct AvibeProjectInfo *info, const char *dir,
                         char *out, ULONG size);

/* TRUE, wenn der Text ein vom Assistenten erzeugtes Makefile ist. */
BOOL AvibeGenIsGeneratedMakefile(const char *text, ULONG length);

/* Quelldateien einer Vorlage (ohne Makefile und Avibe.project). Rueckgabe der
   Anzahl; Pfad und Inhalt der Datei index (0-basiert) holt AvibeGenSource. */
ULONG AvibeGenSourceCount(ULONG type);

/* Pfad (relativ zum Projektordner) und Inhalt einer Vorlagendatei. Rueckgabe:
   Laenge des Inhalts, 0 bei Fehler oder zu kleinem Puffer. */
ULONG AvibeGenSource(ULONG type, ULONG index, const char *name,
                     const char *target, char *path, ULONG pathSize,
                     char *out, ULONG size);

#endif /* AVIBE_PROJECTGEN_H */
