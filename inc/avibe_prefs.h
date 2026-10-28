#ifndef AVIBE_PREFS_H
#define AVIBE_PREFS_H

/*
 * Einstellungen von Avibe Coder und das Einstellungsfenster.
 *
 * Seiten "Editor" und "Shell": Tabbreite (nur Editor), Schriftart und
 * -groesse, Text-, Hintergrund- und Auswahlfarbe, Cursorbreite und
 * Cursor-Blinken. Die Shell hat eigene Werte und ist von den Einstellungen
 * des Editors unabhaengig.
 * Seite "Allgemein": Sitzung merken, Fenster merken, Standardseite unten,
 * Anzeige beim Start, Zeilenende neuer Dokumente, Sicherungskopie,
 * Aufraeumen beim Speichern, Startordner des Oeffnen-Dialogs, Beenden ohne
 * Nachfrage und automatisches Sichern.
 * Seite "Syntax": Syntaxfaerbung ein/aus und eine Farbe je Tokenart.
 * Seite "Development": Projektordner (Projektbaum), Projektname und
 * Make-Befehl (die beiden stehen in der Projektdatei Avibe.project im Ordner).
 *
 * Die Werte liegen in ENVARC:AvibeCoder.prefs (Textdatei, Zeilen
 * "schluessel=wert"). Sie werden dem Editor (AvibeEditor.mcc) ueber das
 * Attribut MUIA_AvibeEditor_Settings uebergeben; der Editor liest sie, wenn
 * sein Fenster geoeffnet wird. "Anwenden" schliesst und oeffnet deshalb das
 * Hauptfenster (main.c).
 */

#include <exec/types.h>
#include <libraries/mui.h>

#include "../editor_mcc/include/mui/AvibeEditor_mcc.h"
#include "avibe_projectfile.h"
#include "avibe_toolchain.h"

#define AVIBE_PREFS_FILE "ENVARC:AvibeCoder.prefs"

#define AVIBE_ID_PREFS_APPLY  320
#define AVIBE_ID_PREFS_SAVE   321
#define AVIBE_ID_PREFS_RESET  322
#define AVIBE_ID_PREFS_CLOSE  323
#define AVIBE_ID_PREFS_FONT   324   /* Schriftdialog der Seite "Editor" */
#define AVIBE_ID_PREFS_SHELLFONT 325 /* Schriftdialog der Seite "Shell" */
#define AVIBE_ID_PREFS_DETECT 326   /* Knopf "SDK erkennen" (Seite Development) */

#define AVIBE_PREFS_DIRLEN    320

/* Seite "Syntax": Farben fuer die Tokenarten 1..10 (Schluesselwort ... Konstante). */
#define AVIBE_SYN_COLORS      10

#define AVIBE_PREFS_FONTLEN   48
#define AVIBE_PREFS_PENLEN    32

struct AvibePrefs
{
    ULONG tabSize;                          /* 2..12 */
    char fontName[AVIBE_PREFS_FONTLEN];     /* ohne ".font"; leer = Systemschrift */
    ULONG fontSize;                         /* 4..48 */
    char textColor[AVIBE_PREFS_PENLEN];     /* MUI-Stiftangabe */
    char backgroundColor[AVIBE_PREFS_PENLEN];
    char markedColor[AVIBE_PREFS_PENLEN];
    ULONG cursorWidth;                      /* 1..6 */
    ULONG cursorBlink;                      /* 0 = aus */
};

/* Seite "Allgemein". Alle Schalter sind 0 oder 1. */
struct AvibeGeneralPrefs
{
    ULONG restoreSession;     /* offene Dokumente merken und wieder oeffnen */
    ULONG rememberWindow;     /* Position und Groesse des Hauptfensters merken */
    ULONG bottomPage;         /* Standardseite unten (0 Info .. 3 Shell) */
    ULONG startLineNumbers;   /* Zeilennummern beim Start */
    ULONG startWhitespace;    /* Leerzeichen und Tabs sichtbar beim Start */
    ULONG startFolding;       /* Code-Folding eingeschaltet */
    ULONG newEol;             /* Zeilenende neuer Dokumente: 0 LF, 1 CRLF */
    ULONG backupOnSave;       /* "<datei>.bak" beim Speichern */
    ULONG trimTrailing;       /* Leerzeichen am Zeilenende beim Speichern */
    ULONG finalNewline;       /* letzte Zeile mit Zeilenumbruch abschliessen */
    ULONG openDirMode;        /* 0 zuletzt benutzter Ordner, 1 fester Ordner */
    char openDir[AVIBE_PREFS_DIRLEN];
    char lastDir[AVIBE_PREFS_DIRLEN];   /* nicht im Fenster, wird gemerkt */
    ULONG saveAllOnQuit;      /* beim Beenden ohne Nachfrage speichern */
    ULONG autosaveMinutes;    /* 0 = aus, sonst 1..60 */
    LONG winLeft, winTop;     /* gemerktes Hauptfenster */
    LONG winWidth, winHeight; /* Breite 0: nichts gemerkt */
    char projectDir[AVIBE_PREFS_DIRLEN];  /* Projektordner (leer = keins) */
    char shellPath[AVIBE_PREFS_DIRLEN];   /* zusaetzliche Suchpfade der Shell, durch Komma getrennt */
    char compiler[64];        /* Compiler-Befehl (leer = gcc) */
    char stdFlags[96];        /* Standardoptionen (leer = -Wall -Wextra -O2) */
    char incDir[AVIBE_PREFS_DIRLEN];      /* SDK: Include-Ordner (-I) */
    char libDir[AVIBE_PREFS_DIRLEN];      /* SDK: Bibliotheksordner (-L) */
    ULONG syntaxEnabled;      /* Seite "Syntax": Faerbung eingeschaltet */
    char syntaxColors[AVIBE_SYN_COLORS][AVIBE_PREFS_PENLEN]; /* MUI-Stiftangaben */
};

/* Bedienelemente der Seite "Allgemein". */
struct AvibeGeneralControls
{
    Object *restoreCheck;
    Object *rememberCheck;
    Object *bottomCycle;
    Object *lineNumbersCheck;
    Object *whitespaceCheck;
    Object *foldingCheck;
    Object *eolCycle;
    Object *backupCheck;
    Object *trimCheck;
    Object *finalNewlineCheck;
    Object *dirCycle;
    Object *dirString;
    Object *quitCheck;
    Object *autosaveSlider;
};

/* Bedienelemente der Seite "Syntax". */
struct AvibeSyntaxControls
{
    Object *enabledCheck;
    Object *pens[AVIBE_SYN_COLORS];
};

/* Bedienelemente der Seite "Development". */
struct AvibeDevControls
{
    Object *projectString;
    Object *nameString;
    Object *makeString;
    Object *projCompilerString; /* Compiler dieses Projekts (leer = global) */
    Object *projFlagsString;    /* Standardoptionen dieses Projekts (leer = global) */
    Object *pathString;     /* zusaetzliche Suchpfade der Shell */
    Object *compilerString; /* Compiler-Befehl */
    Object *flagsString;    /* Standardoptionen */
    Object *incString;      /* SDK: Include-Ordner */
    Object *libString;      /* SDK: Bibliotheksordner */
    Object *detectButton;   /* "SDK erkennen" */
    Object *sdkText;        /* Ergebnis der Erkennung */
};

/* Bedienelemente einer Seite (tabSlider ist bei der Shell NULL). */
struct AvibePrefsControls
{
    Object *tabSlider;
    Object *fontString;
    Object *fontSizeSlider;
    Object *textPen;
    Object *backgroundPen;
    Object *markedPen;
    Object *cursorSlider;
    Object *blinkCheck;
};

struct AvibePrefsWindow
{
    Object *app;
    Object *window;
    Object *pageList;
    Object *pages;
    struct AvibePrefsControls editorControls;
    struct AvibePrefsControls shellControls;
    struct AvibeGeneralControls generalControls;
    struct AvibeSyntaxControls syntaxControls;
    struct AvibeDevControls devControls;
    struct AvibePrefs prefs;                /* Editor, zuletzt angewendet */
    struct AvibePrefs shellPrefs;           /* Shell, zuletzt angewendet */
};

/* Ergebnis von AvibePrefsHandle(). */
enum AvibePrefsResult
{
    AVIBE_PREFS_NOT_MINE,   /* ReturnID gehoert nicht zu den Einstellungen */
    AVIBE_PREFS_DONE,       /* erledigt, nichts weiter zu tun */
    AVIBE_PREFS_APPLY       /* Werte haben sich geaendert: Editoren neu aufbauen */
};

void AvibePrefsDefaults(struct AvibePrefs *prefs);

/* Liest die Datei; FALSE, wenn sie fehlt oder nichts Brauchbares enthaelt
   (prefs enthaelt dann die Standardwerte). Ungueltige Werte werden begrenzt. */
BOOL AvibePrefsLoad(struct AvibePrefs *prefs, struct AvibePrefs *shellPrefs);
BOOL AvibePrefsSave(const struct AvibePrefs *prefs,
                    const struct AvibePrefs *shellPrefs);

/* Wandelt die Einstellungen in die Struktur des Editors um. */
void AvibePrefsToEditor(const struct AvibePrefs *prefs,
                        struct AvibeEditorSettings *settings);

/*
 * Einstellungen, die neue Editoren bzw. die Shell-Ausgabe erhalten
 * (MUIA_AvibeEditor_Settings). Gueltig ab AvibePrefsInit().
 */
const struct AvibeEditorSettings *AvibePrefsEditorSettings(void);
const struct AvibeEditorSettings *AvibePrefsShellSettings(void);

/* Angewendete Werte der Seite "Allgemein" (enthaelt auch die Syntaxfarben). */
const struct AvibeGeneralPrefs *AvibePrefsGeneral(void);

/*
 * Projektordner: der angewendete Wert (leer = kein Projekt). Er wird beim
 * Beenden zusammen mit dem letzten Dateiordner gesichert.
 */
const char *AvibePrefsProjectDir(void);

/* Zusaetzliche Suchpfade fuer Befehle der eingebauten Shell (Komma-Liste). */
const char *AvibePrefsShellPath(void);

/* Globale Compiler-Konfiguration (Seite Development); nie NULL. Leere Felder
   bedeuten Standardwerte (siehe avibe_toolchain.h). */
const struct AvibeToolchain *AvibePrefsToolchain(void);
void AvibePrefsSetProjectDir(CONST_STRPTR dir);

/* Name, Make-Befehl, Compiler und Standardoptionen des Projekts, wie sie die
   Seite "Development" zeigt (nach jedem Oeffnen eines Projekts setzen;
   NULL = leer). */
void AvibePrefsSetProjectInfo(const struct AvibeProjectInfo *info);

/* Name, Make-Befehl, Compiler und Standardoptionen aus den Feldern der Seite
   "Development" (andere Felder von info werden geleert). */
void AvibePrefsDevelopmentInfo(const struct AvibePrefsWindow *pw,
                               struct AvibeProjectInfo *info);

/* Syntaxfaerbung eingeschaltet? */
BOOL AvibePrefsSyntaxEnabled(void);

/*
 * Farbtabelle fuer MUIA_AvibeEditor_SyntaxColors: AVIBE_SYN_TYPES Eintraege,
 * Index = Tokenart (AVIBE_TOK_xxx), Wert AVIBE_SYN_RGB(0xRRGGBB) oder 0.
 * Bleibt bis zum naechsten "Anwenden" gueltig.
 */
const ULONG *AvibePrefsSyntaxTable(void);

/*
 * Pfad fuer den Oeffnen- und Speichern-Dialog: "Ordner/" nach den
 * Einstellungen (zuletzt benutzter oder fester Ordner), sonst der Ordner von
 * docPath. out bleibt leer, wenn nichts bekannt ist.
 */
void AvibePrefsInitialPath(char *out, ULONG size, CONST_STRPTR docPath);

/* Ordner einer benutzten Datei merken (wird beim Beenden gesichert). */
void AvibePrefsRememberPath(CONST_STRPTR filePath);

/*
 * Beim Beenden: Fensterposition und letzten Ordner sichern. Die Datei wird
 * dazu gelesen und mit den gespeicherten Editor- und Shell-Werten (nicht den
 * nur angewendeten) neu geschrieben.
 */
void AvibePrefsSaveState(struct AvibePrefsWindow *pw, Object *window);

/* Datei laden (oder Standardwerte) und fuer neue Editoren bereithalten. */
void AvibePrefsInit(struct AvibePrefsWindow *pw);

Object *AvibePrefsCreateWindow(struct AvibePrefsWindow *pw);
void AvibePrefsAttach(struct AvibePrefsWindow *pw, Object *app);

/* Felder der Seite "Development" auf den angewendeten Projektordner und die
   gesetzten Projektangaben bringen (wenn das Projekt per Menue wechselt). */
void AvibePrefsRefreshDevelopment(struct AvibePrefsWindow *pw);

/* Fenster oeffnen; die Bedienelemente zeigen die angewendeten Werte. */
void AvibePrefsShow(struct AvibePrefsWindow *pw);

/* Einstellungsfenster nach vorn holen (wenn es offen ist). */
void AvibePrefsToFront(struct AvibePrefsWindow *pw);

enum AvibePrefsResult AvibePrefsHandle(struct AvibePrefsWindow *pw,
                                       LONG returnID);

#endif /* AVIBE_PREFS_H */
