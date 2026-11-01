#ifndef AVIBE_WINDOWS_H
#define AVIBE_WINDOWS_H

#include <libraries/mui.h>

struct AvibeShell;
struct AvibeFindAll;
struct AvibeSymList;
struct AvibeProject;
struct AvibeBuild;

/* Zentrale Startkonfiguration des Hauptfensters. */
#define AVIBE_WINDOW_TITLE "Avibe Coder"

/* NULL verwendet den von MUI gewaehlten Standard-Screen. */
#define AVIBE_WINDOW_PUBLIC_SCREEN NULL

/* Hauptlayout. tabsGroup nimmt die Dokumentreiter auf, pageGroup die
 * Editoren der offenen Dokumente (beide werden zur Laufzeit gefuellt). shell liefert die Oberflaeche
 * des Reiters "Terminal (Shell)" (AvibeShellInit() vorher aufrufen); symList
 * liefert die Listen der Reiter Fkt/Str/Sym (AvibeSymListCreateViews() vorher);
 * project erhaelt den Projektbaum (tree, treeView); build liefert den Reiter
 * "Build" (AvibeBuildInit() vorher aufrufen). */
Object *AvibeCreateEditorLayout(Object **tabsGroupOut, Object **pageGroupOut,
                                Object **statusTextOut, struct AvibeShell *shell,
                                struct AvibeFindAll *findAll,
                                struct AvibeSymList *symList,
                                struct AvibeProject *project,
                                struct AvibeBuild *build,
                                Object *toolbar);
Object *AvibeCreateEditorWindow(Object *layout);

/* Offenes Hauptfenster an den Bildschirm anpassen (maximize: ganze Flaeche). */
void AvibeFitWindowToScreen(Object *windowObject, BOOL maximize);

/* Aboutbox-Fenster erzeugen (noch nicht geoeffnet, noch nicht Teil einer
 * Anwendung). Liefert NULL, wenn Aboutbox.mcc nicht installiert ist. */
Object *AvibeCreateAboutWindow(void);

#endif
