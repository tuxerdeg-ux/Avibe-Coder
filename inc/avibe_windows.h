#ifndef AVIBE_WINDOWS_H
#define AVIBE_WINDOWS_H

#include <libraries/mui.h>

struct AvibeShell;
struct AvibeFindAll;

/* Zentrale Startkonfiguration des Hauptfensters. */
#define AVIBE_WINDOW_TITLE "Avibe Coder"
#define AVIBE_WINDOW_WIDTH  1100
#define AVIBE_WINDOW_HEIGHT 700
#define AVIBE_WINDOW_LEFT   20
#define AVIBE_WINDOW_TOP    20

/* NULL verwendet den von MUI gewaehlten Standard-Screen. */
#define AVIBE_WINDOW_PUBLIC_SCREEN NULL

/* Hauptlayout. tabsGroup nimmt die Dokumentreiter auf, pageGroup die
 * Editoren der offenen Dokumente (beide werden zur Laufzeit gefuellt). shell liefert die Oberflaeche
 * des Reiters "Terminal (Shell)" (AvibeShellInit() vorher aufrufen). */
Object *AvibeCreateEditorLayout(Object **tabsGroupOut, Object **pageGroupOut,
                                Object **statusTextOut, struct AvibeShell *shell,
                                struct AvibeFindAll *findAll);
Object *AvibeCreateSearchWindow(Object **findStringOut,
                                Object **replaceStringOut,
                                Object **caseSensitiveOut,
                                Object **searchModeOut,
                                Object **backwardsOut,
                                Object **wrapOut,
                                Object **findButtonOut,
                                Object **replaceButtonOut,
                                Object **closeButtonOut);
Object *AvibeCreateEditorWindow(Object *layout);

/* Aboutbox-Fenster erzeugen (noch nicht geoeffnet, noch nicht Teil einer
 * Anwendung). Liefert NULL, wenn Aboutbox.mcc nicht installiert ist. */
Object *AvibeCreateAboutWindow(void);

#endif
