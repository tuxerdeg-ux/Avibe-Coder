#ifndef AVIBE_BUILD_H
#define AVIBE_BUILD_H

/*
 * Build: startet den Make-Befehl des Projekts, zeigt seine Ausgabe live im
 * Reiter "Build" und macht Fehler- und Warnzeilen ("datei:zeile:spalte:")
 * per Doppelklick anspringbar. Das Starten (Alles speichern, Makefile
 * erneuern, Befehl waehlen) erledigt main.c; dieses Modul fuehrt den Lauf aus.
 */

#include <exec/types.h>
#include <exec/tasks.h>
#include <libraries/mui.h>

#include "avibe_buildparse.h"

struct AvibeWorkspace;
struct AvibeRunner;

/* ReturnIDs */
#define AVIBE_ID_BUILD_RUN    360
#define AVIBE_ID_BUILD_CLEAN  361
#define AVIBE_ID_BUILD_STOP   362
#define AVIBE_ID_BUILD_CLEAR  363
#define AVIBE_ID_BUILD_JUMP   364   /* Doppelklick auf eine Zeile (Reiter Build) */
#define AVIBE_ID_BUILD_DIAGJUMP 365 /* Doppelklick im Reiter Debugging Infos */
/* Name der Logdatei im Projektordner (komplette Ausgabe des letzten Builds). */
#define AVIBE_BUILD_LOGFILE   "build.log"

#define AVIBE_ID_BUILD_START  366   /* Knopf "Starten" (Programm ausfuehren) */

/* Seite "Debugging Infos" im unteren Registergruppen-Reiter */
#define AVIBE_BUILD_DIAG_PAGE 2

#define AVIBE_BUILD_MAXROWS   4000
#define AVIBE_BUILD_MAXLOCS   1000
#define AVIBE_BUILD_LINELEN   400
#define AVIBE_BUILD_DIRLEN    320

struct AvibeBuildLocation
{
    char file[AVIBE_BUILD_FILELEN];
    ULONG line;
    ULONG column;
};

struct AvibeBuild
{
    Object *app;
    Object *list;
    Object *runButton;
    Object *startButton;         /* "Starten": gebautes Programm ausfuehren */
    Object *cleanButton;
    Object *stopButton;
    Object *clearButton;
    Object *diagList;            /* Meldungen im Reiter Debugging Infos */
    Object *diagSummary;
    Object *pages;               /* untere Registergruppe (zum Umschalten) */

    struct Task *mainTask;
    LONG sigBit;                 /* -1: nicht angelegt */
    BOOL ready;

    struct AvibeRunner *run;     /* laufender Befehl oder NULL */
    char dir[AVIBE_BUILD_DIRLEN];    /* Projektordner des Laufs */
    char partial[AVIBE_BUILD_LINELEN];
    ULONG partialLength;
    UBYTE escState;
    ULONG errors;
    ULONG warnings;
    ULONG rows;
    BOOL truncated;
    char label[64];              /* "Bauen", "Aufraeumen" oder "Starten" */
    BOOL program;                /* Lauf ist das Programm selbst, kein Build */
    void *log;                   /* FILE *: build.log im Projektordner (nur Builds) oder NULL */

    char **lines;                /* AVIBE_BUILD_MAXROWS Zeilentexte */
    LONG *rowLocation;           /* Zeile -> Index in locations oder -1 */
    struct AvibeBuildLocation *locations;
    ULONG locationCount;

    char **diagLines;            /* Meldungen (Fehler/Warnungen) */
    struct AvibeBuildLocation *diagLocations;   /* line 0 = kein Sprung */
    ULONG diagRows;
    char diagText[200];
};

BOOL AvibeBuildInit(struct AvibeBuild *build);
Object *AvibeBuildCreateLayout(struct AvibeBuild *build);

/* Oberflaeche des Reiters "Debugging Infos": Liste der Fehler und Warnungen
   mit Datei, Zeile und Spalte; Doppelklick springt in das Dokument.
   Nach AvibeBuildCreateLayout() aufrufen. */
Object *AvibeBuildCreateDiagLayout(struct AvibeBuild *build);
void AvibeBuildAttach(struct AvibeBuild *build, Object *app);
ULONG AvibeBuildSignalMask(const struct AvibeBuild *build);
void AvibeBuildPoll(struct AvibeBuild *build);
void AvibeBuildFree(struct AvibeBuild *build);

BOOL AvibeBuildIsRunning(const struct AvibeBuild *build);

/*
 * Befehl im Ordner dir starten (Ausgabe leeren, Zaehler zuruecksetzen).
 * label erscheint in der Zusammenfassung. FALSE, wenn schon ein Lauf aktiv
 * ist oder der Start misslingt.
 */
BOOL AvibeBuildStart(struct AvibeBuild *build, CONST_STRPTR dir,
                     CONST_STRPTR command, CONST_STRPTR label,
                     CONST_STRPTR paths);

/*
 * Wie AvibeBuildStart, aber fuer das gebaute Programm: die Zusammenfassung
 * zaehlt keine Fehler/Warnungen, sondern meldet "beendet". Die Ausgabe des
 * Programms (auch stderr) steht im Reiter Build; Stopp sendet Ctrl-C.
 */
BOOL AvibeBuildStartProgram(struct AvibeBuild *build, CONST_STRPTR dir,
                            CONST_STRPTR command, CONST_STRPTR paths);

/*
 * Text (z. B. ein Absturz- oder Enforcer-Log) in den Reiter Build laden: jede
 * Zeile mit "datei.c:zeile" ist per Doppelklick anspringbar (Dateien relativ
 * zu dir). Nur, wenn gerade kein Lauf aktiv ist.
 */
void AvibeBuildShowText(struct AvibeBuild *build, CONST_STRPTR dir,
                        CONST_STRPTR label, CONST_STRPTR text);

void AvibeBuildAbort(struct AvibeBuild *build);

/* Stopp-, Leeren- und Doppelklick bearbeiten; TRUE, wenn returnID passte.
   (Bauen/Aufraeumen beantwortet main.c.) */
BOOL AvibeBuildHandle(struct AvibeBuild *build, struct AvibeWorkspace *ws,
                      LONG returnID);

#endif /* AVIBE_BUILD_H */
