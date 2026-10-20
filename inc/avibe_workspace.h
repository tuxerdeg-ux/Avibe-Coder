#ifndef AVIBE_WORKSPACE_H
#define AVIBE_WORKSPACE_H

#include <exec/types.h>
#include <libraries/mui.h>

#include "avibe_document.h"

/* Hoechstzahl gleichzeitig offener Dokumente. */
#define AVIBE_MAX_DOCUMENTS 32

/* ReturnIDs der Reiter: Basis plus Slot-Nummer des Dokuments. */
#define AVIBE_ID_TAB_SELECT 100
#define AVIBE_ID_TAB_CLOSE  200

/* Datei, in der die zuletzt offenen Dokumente gemerkt werden. */
#define AVIBE_SESSION_FILE "ENVARC:AvibeCoder.session"

struct AvibeWorkspace
{
    struct AvibeDocumentContext context;
    Object *app;
    Object *window;
    Object *tabsGroup;   /* enthaelt die Reiter */
    Object *pageGroup;   /* Seitenwechsler mit den Editoren */
    struct AvibeDocument *docs[AVIBE_MAX_DOCUMENTS]; /* in Reiterreihenfolge */
    ULONG count;
    LONG active;
    ULONG slotsUsed;
    BOOL showLineNumbers;
    BOOL showWhitespace;
    struct AvibeDocument *titleDoc; /* fuer den Abgleich des Fenstertitels */
    char titleLabel[96];
};

void AvibeWorkspaceInit(struct AvibeWorkspace *ws, Object *app, Object *window,
                        Object *tabsGroup, Object *pageGroup);

/* Gibt die Dokumentstrukturen frei (die MUI-Objekte gehoeren der Anwendung). */
void AvibeWorkspaceFree(struct AvibeWorkspace *ws);

struct AvibeDocument *AvibeWorkspaceActiveDocument(struct AvibeWorkspace *ws);
Object *AvibeWorkspaceActiveEditor(struct AvibeWorkspace *ws);

/* Neues leeres Dokument in einem neuen Reiter. */
BOOL AvibeWorkspaceNew(struct AvibeWorkspace *ws);

/* Datei ueber den Dateidialog oeffnen; eine bereits offene Datei wird nur
   in den Vordergrund geholt. */
void AvibeWorkspaceOpen(struct AvibeWorkspace *ws);
BOOL AvibeWorkspaceOpenPath(struct AvibeWorkspace *ws, CONST_STRPTR path,
                            BOOL quiet);

BOOL AvibeWorkspaceSave(struct AvibeWorkspace *ws, BOOL forceDialog);
void AvibeWorkspaceSaveAll(struct AvibeWorkspace *ws);

/* Reiter nach Slot-Nummer in den Vordergrund holen bzw. schliessen. */
void AvibeWorkspaceActivateSlot(struct AvibeWorkspace *ws, LONG slot);
void AvibeWorkspaceCloseSlot(struct AvibeWorkspace *ws, LONG slot);
void AvibeWorkspaceCloseActive(struct AvibeWorkspace *ws);

/* Dokument in den Vordergrund holen (nichts passiert, wenn es nicht offen ist). */
void AvibeWorkspaceActivateDocument(struct AvibeWorkspace *ws,
                                    struct AvibeDocument *doc);

/* Naechsten (+1) oder vorherigen (-1) Reiter in den Vordergrund holen. */
void AvibeWorkspaceCycle(struct AvibeWorkspace *ws, LONG direction);

/* Fragt bei jedem geaenderten Dokument nach und zum Schluss, ob das
   Programm wirklich beendet werden soll. */
BOOL AvibeWorkspaceConfirmQuit(struct AvibeWorkspace *ws);

/* Dokument aus einer Absturzsicherung anlegen: Text, optional der Pfad der
   urspruenglichen Datei; es gilt als geaendert (NULL-Pfad: unbenannt). */
BOOL AvibeWorkspaceAddRecovered(struct AvibeWorkspace *ws, CONST_STRPTR path,
                                CONST_STRPTR text);

void AvibeWorkspaceSaveSession(struct AvibeWorkspace *ws);
void AvibeWorkspaceRestoreSession(struct AvibeWorkspace *ws);

/* Reiterbeschriftungen und Fenstertitel mit dem Zustand der Editoren
   abgleichen (Aenderungsstern). */
void AvibeWorkspaceRefresh(struct AvibeWorkspace *ws);

void AvibeWorkspaceSetLineNumbers(struct AvibeWorkspace *ws, BOOL show);
void AvibeWorkspaceSetWhitespace(struct AvibeWorkspace *ws, BOOL show);

#endif /* AVIBE_WORKSPACE_H */
