#ifndef AVIBE_GOTOWIN_H
#define AVIBE_GOTOWIN_H

/* Kleines Fenster "Gehe zu Zeile" (Strg-G / Menue Bearbeiten). */

#include <exec/types.h>
#include <libraries/mui.h>

#include "avibe_workspace.h"

#define AVIBE_ID_GOTO_OK      380
#define AVIBE_ID_GOTO_CANCEL  381

struct AvibeGotoWin
{
    Object *app;
    Object *window;
    Object *lineString;
    Object *prompt;
};

void AvibeGotoWinInit(struct AvibeGotoWin *g);
Object *AvibeGotoWinCreate(struct AvibeGotoWin *g);
void AvibeGotoWinAttach(struct AvibeGotoWin *g, Object *app);

/* Fenster mit der aktuellen Zeile und dem Zeilenbereich oeffnen. */
void AvibeGotoWinShow(struct AvibeGotoWin *g, struct AvibeWorkspace *ws);

/* ReturnID des Fensters; TRUE, wenn sie dazugehoerte. */
BOOL AvibeGotoWinHandle(struct AvibeGotoWin *g, struct AvibeWorkspace *ws,
                        LONG returnID);

#endif
