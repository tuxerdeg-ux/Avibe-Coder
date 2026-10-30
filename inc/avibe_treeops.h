#ifndef AVIBE_TREEOPS_H
#define AVIBE_TREEOPS_H

/*
 * Dateioperationen im Projektbaum (Menue Projekt): Neue Datei, Neuer Ordner,
 * Umbenennen und Loeschen. Neue Datei/Neuer Ordner legen im gewaehlten Ordner
 * an (bei einer gewaehlten Datei in deren Ordner, ohne Auswahl im
 * Projektordner). Umbenennen und Loeschen verweigern, solange betroffene
 * Dateien im Editor offen sind; Ordner muessen zum Loeschen leer sein. Eine
 * zur Datei gehoerende .info-Datei wird mit umbenannt bzw. geloescht.
 */

#include <exec/types.h>
#include <libraries/mui.h>

#include "avibe_project.h"
#include "avibe_workspace.h"

#define AVIBE_ID_TREEOPS_OK      370
#define AVIBE_ID_TREEOPS_CANCEL  371

enum AvibeTreeOpsMode
{
    AVIBE_TREEOPS_NEWFILE = 0,
    AVIBE_TREEOPS_NEWDIR,
    AVIBE_TREEOPS_RENAME
};

struct AvibeTreeOps
{
    Object *app;
    Object *window;
    Object *nameString;
    Object *prompt;
    ULONG mode;
    char folder[AVIBE_PROJECT_PATHLEN];   /* Zielordner (Neu) */
    char oldPath[AVIBE_PROJECT_PATHLEN];  /* Eintrag (Umbenennen) */
};

void AvibeTreeOpsInit(struct AvibeTreeOps *ops);
Object *AvibeTreeOpsCreateWindow(struct AvibeTreeOps *ops);
void AvibeTreeOpsAttach(struct AvibeTreeOps *ops, Object *app);

/* Namensfenster oeffnen (Neue Datei, Neuer Ordner, Umbenennen). */
void AvibeTreeOpsBegin(struct AvibeTreeOps *ops, struct AvibeProject *project,
                       ULONG mode);

/* Gewaehlten Eintrag nach Rueckfrage loeschen. */
void AvibeTreeOpsDelete(struct AvibeTreeOps *ops, struct AvibeProject *project,
                        struct AvibeWorkspace *ws);

/* ReturnID des Namensfensters; TRUE, wenn sie dazugehoerte. */
BOOL AvibeTreeOpsHandle(struct AvibeTreeOps *ops, struct AvibeProject *project,
                        struct AvibeWorkspace *ws, LONG returnID);

#endif
