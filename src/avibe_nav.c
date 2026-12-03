/*
 * Avibe Coder - Zurueck / Vorwaerts zwischen besuchten Stellen (siehe avibe_nav.h)
 */

#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <stdio.h>
#include <string.h>

#include <mui/AvibeEditor_mcc.h>

#include "avibe_document.h"
#include "avibe_nav.h"
#include "avibe_navhist.h"
#include "avibe_workspace.h"

static struct AvibeNavHist history;   /* gross (2 x 50 Stellen): nicht auf den Stack */

void AvibeNavReset(void)
{
    AvibeNavHistInit(&history);
}

/* Aktuelle Stelle des aktiven Dokuments; FALSE bei unbenanntem Dokument. */
static BOOL CurrentPlace(struct AvibeWorkspace *ws, struct AvibeNavPlace *place)
{
    struct AvibeDocument *doc = AvibeWorkspaceActiveDocument(ws);
    ULONG y = 0, x = 0;

    if (doc == NULL || doc->editor == NULL || doc->path == NULL ||
        doc->path[0] == '\0')
        return FALSE;

    memset(place, 0, sizeof(*place));
    snprintf(place->path, sizeof(place->path), "%s", doc->path);
    get(doc->editor, MUIA_AvibeEditor_CursorY, &y);
    get(doc->editor, MUIA_AvibeEditor_CursorX, &x);
    place->line = y + 1;
    place->column = x;
    return TRUE;
}

void AvibeNavRemember(struct AvibeWorkspace *ws)
{
    struct AvibeNavPlace place;

    if (ws != NULL && CurrentPlace(ws, &place))
        AvibeNavHistPush(&history, &place);
}

static BOOL GoTo(struct AvibeWorkspace *ws, const struct AvibeNavPlace *place)
{
    struct AvibeDocument *doc;
    ULONG folded = 0;

    if (!AvibeWorkspaceOpenPath(ws, place->path, FALSE))
        return FALSE;
    doc = AvibeWorkspaceActiveDocument(ws);
    if (doc == NULL || doc->editor == NULL)
        return FALSE;

    AvibeWorkspaceActivateDocument(ws, doc);
    get(doc->editor, MUIA_AvibeEditor_FoldedBlocks, &folded);
    if (folded > 0)
        DoMethod(doc->editor, MUIM_AvibeEditor_UnfoldAll);
    set(doc->editor, MUIA_AvibeEditor_CursorY, place->line > 0 ? place->line - 1 : 0);
    set(doc->editor, MUIA_AvibeEditor_CursorX, place->column);
    if (ws->window != NULL)
        set(ws->window, MUIA_Window_ActiveObject, (ULONG)doc->editor);
    return TRUE;
}

BOOL AvibeNavBack(struct AvibeWorkspace *ws)
{
    struct AvibeNavPlace cur, target;
    BOOL haveCur;

    if (ws == NULL)
        return FALSE;
    haveCur = CurrentPlace(ws, &cur);
    if (!AvibeNavHistBack(&history, haveCur ? &cur : NULL, &target))
        return FALSE;
    return GoTo(ws, &target);
}

BOOL AvibeNavForward(struct AvibeWorkspace *ws)
{
    struct AvibeNavPlace cur, target;
    BOOL haveCur;

    if (ws == NULL)
        return FALSE;
    haveCur = CurrentPlace(ws, &cur);
    if (!AvibeNavHistForward(&history, haveCur ? &cur : NULL, &target))
        return FALSE;
    return GoTo(ws, &target);
}
