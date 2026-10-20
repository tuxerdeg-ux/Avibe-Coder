#ifndef AVIBE_PREFS_H
#define AVIBE_PREFS_H

/*
 * Einstellungen von Avibe Coder und das Einstellungsfenster.
 *
 * Stufe 1 (Seiten "Editor" und "Shell"): Tabbreite (nur Editor), Schriftart
 * und -groesse, Text-, Hintergrund- und Auswahlfarbe, Cursorbreite und
 * Cursor-Blinken. Die Shell hat eigene Werte und ist von den Einstellungen
 * des Editors unabhaengig. Die Seiten "Allgemein" und "Development" sind noch
 * leer.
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

#define AVIBE_PREFS_FILE "ENVARC:AvibeCoder.prefs"

#define AVIBE_ID_PREFS_APPLY  320
#define AVIBE_ID_PREFS_SAVE   321
#define AVIBE_ID_PREFS_RESET  322
#define AVIBE_ID_PREFS_CLOSE  323
#define AVIBE_ID_PREFS_FONT   324   /* Schriftdialog der Seite "Editor" */
#define AVIBE_ID_PREFS_SHELLFONT 325 /* Schriftdialog der Seite "Shell" */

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

/* Datei laden (oder Standardwerte) und fuer neue Editoren bereithalten. */
void AvibePrefsInit(struct AvibePrefsWindow *pw);

Object *AvibePrefsCreateWindow(struct AvibePrefsWindow *pw);
void AvibePrefsAttach(struct AvibePrefsWindow *pw, Object *app);

/* Fenster oeffnen; die Bedienelemente zeigen die angewendeten Werte. */
void AvibePrefsShow(struct AvibePrefsWindow *pw);

enum AvibePrefsResult AvibePrefsHandle(struct AvibePrefsWindow *pw,
                                       LONG returnID);

#endif /* AVIBE_PREFS_H */
