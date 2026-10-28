#ifndef AVIBE_SHELL_H
#define AVIBE_SHELL_H

/*
 * Shell im Reiter "Terminal (Shell)" (Weg A: Befehlszeile mit Ausgabefenster).
 *
 * Unten im Reiter steht eine Eingabezeile, darueber die Ausgabe. Jeder Befehl
 * laeuft als eigener AmigaDOS-Prozess (SystemTags); seine Ausgabe wird ueber
 * eine PIPE: vom Runner (avibe_runner.c, auch fuer den Build) gelesen und
 * waehrend der Laufzeit in die Ausgabe uebernommen. Programme, die den Bildschirm steuern oder Eingaben
 * lesen (more, ed, Rueckfragen), gehoeren nicht dazu: ihr Eingabekanal ist
 * NIL:.
 */

#include <exec/types.h>
#include <exec/tasks.h>
#include <libraries/mui.h>

/* ReturnIDs der Shell. */
#define AVIBE_ID_SHELL_RUN   300
#define AVIBE_ID_SHELL_STOP  301
#define AVIBE_ID_SHELL_CLEAR 302

#define AVIBE_SHELL_HISTORY  50
#define AVIBE_SHELL_PATHLEN  512
#define AVIBE_SHELL_CMDLEN   512

struct AvibeRunner;

struct AvibeShell
{
    Object *app;
    Object *output;       /* schreibgeschuetzter Textbereich */
    Object *input;        /* Eingabezeile (eigene Klasse mit Verlauf) */
    Object *cwdText;      /* zeigt den Ordner an */
    Object *stopButton;
    Object *clearButton;
    BOOL ready;           /* AvibeShellInit() ist gelungen */
    struct MUI_CustomClass *inputClass;
    struct AvibeRunner *run;     /* laufender Befehl oder NULL */
    struct Task *mainTask;
    LONG sigBit;                 /* -1: noch nicht angelegt */
    char cwd[AVIBE_SHELL_PATHLEN];
    char cwdLabel[AVIBE_SHELL_PATHLEN + 16];
    BOOL cwdFixed;               /* nach "cd" gilt der Ordner, nicht das Dokument */
    BOOL atLineStart;            /* Ausgabe endet mit Zeilenumbruch */
    UBYTE escState;              /* Zustand der Steuerzeichen-Filterung */
    ULONG lines;                 /* Zeilen in der Ausgabe (zum Kuerzen) */
    STRPTR history[AVIBE_SHELL_HISTORY];
    LONG historyCount;
    LONG historyPos;
};

/* Signal und Eingabeklasse anlegen. Vor AvibeShellCreateLayout(). */
BOOL AvibeShellInit(struct AvibeShell *shell);

/* Oberflaeche des Reiters (Ausgabe, Ordner, Eingabezeile, Knoepfe). */
Object *AvibeShellCreateLayout(struct AvibeShell *shell);

/* Benachrichtigungen verdrahten; nach dem Anlegen der Anwendung aufrufen. */
void AvibeShellAttach(struct AvibeShell *shell, Object *app);

/* Signalmaske fuer Wait() in der Hauptschleife (0, wenn nicht bereit). */
ULONG AvibeShellSignalMask(const struct AvibeShell *shell);

/* Neue Ausgabe uebernehmen und ein beendetes Kommando abschliessen. */
void AvibeShellPoll(struct AvibeShell *shell);

/* Eingabezeile ausfuehren. documentPath: Pfad des aktiven Dokuments oder NULL. */
void AvibeShellRun(struct AvibeShell *shell, CONST_STRPTR documentPath);

/* Laufenden Befehl abbrechen (Ctrl-C an den Befehlsprozess). */
void AvibeShellAbort(struct AvibeShell *shell);

/* Ausgabe leeren. */
void AvibeShellClear(struct AvibeShell *shell);

/* Aufraeumen; nach dem Freigeben der MUI-Objekte aufrufen. */
void AvibeShellFree(struct AvibeShell *shell);

#endif /* AVIBE_SHELL_H */
