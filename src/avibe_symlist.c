#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <exec/memory.h>
#include <exec/exectags.h>
#include <libraries/mui.h>
#include <mui/NListview_mcc.h>
#include <mui/NList_mcc.h>
#include <mui/AvibeEditor_mcc.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <stdio.h>
#include <string.h>

#include <avibe_highlight.h>
#include <avibe_symbols.h>
#include "../editor_mcc/include/mui/AvibeEditor_mcc.h"

#include "avibe_document.h"
#include "avibe_editor.h"
#include "avibe_log.h"
#include "avibe_symlist.h"
#include "avibe_syntax.h"
#include "avibe_nav.h"
#include "avibe_workspace.h"
#include "avibe_locale.h"
#include "avibe_msg.h"

BOOL AvibeSymListInit(struct AvibeSymList *sl)
{
    memset(sl, 0, sizeof(*sl));
    sl->debounceOpen = AvibeDebounceOpen(&sl->debounce);
    if (!sl->debounceOpen)
        AVIBE_LOG("SYMLIST: Zeitgeber fehlt, Listen ohne Pause nachgefuehrt\n");
    return TRUE;
}

BOOL AvibeSymListCreateViews(struct AvibeSymList *sl)
{
    ULONG i;

    for (i = 0; i < AVIBE_SYMLIST_KINDS; i++)
    {
        sl->views[i] = NListviewObject,
            MUIA_NListview_NList, sl->lists[i] = NListObject,
                MUIA_NList_Format, "",
                MUIA_NList_Title, FALSE,
            End,
            MUIA_Weight, 100,
        End;

        if (sl->views[i] == NULL || sl->lists[i] == NULL)
            return FALSE;
    }

    sl->summaryText = TextObject,
        MUIA_Text_Contents, "",
        MUIA_Weight, 0,
    End;

    return sl->summaryText != NULL;
}

void AvibeSymListAttach(struct AvibeSymList *sl, Object *app)
{
    static const LONG ids[AVIBE_SYMLIST_KINDS] =
    {
        AVIBE_ID_SYMLIST_FUNC, AVIBE_ID_SYMLIST_STR, AVIBE_ID_SYMLIST_SYM
    };
    ULONG i;

    for (i = 0; i < AVIBE_SYMLIST_KINDS; i++)
    {
        if (sl->lists[i] != NULL)
            DoMethod(sl->lists[i], MUIM_Notify, MUIA_NList_DoubleClick,
                     MUIV_EveryTime, app, 2, MUIM_Application_ReturnID, ids[i]);
    }
}

static void SetSummary(struct AvibeSymList *sl, CONST_STRPTR text)
{
    snprintf(sl->summary, sizeof(sl->summary), "%s", text);
    set(sl->summaryText, MUIA_Text_Contents, sl->summary);
}

/* Listen leeren und die Zwischenspeicher freigeben. */
static void ClearLists(struct AvibeSymList *sl)
{
    ULONG i;

    for (i = 0; i < AVIBE_SYMLIST_KINDS; i++)
    {
        if (sl->lists[i] != NULL)
            DoMethod(sl->lists[i], MUIM_NList_Clear);
        if (sl->index[i] != NULL)
            FreeVec(sl->index[i]);
        sl->index[i] = NULL;
        sl->indexCount[i] = 0;
    }

    if (sl->syms != NULL)
        FreeVec(sl->syms);
    if (sl->rows != NULL)
        FreeVec(sl->rows);
    sl->syms = NULL;
    sl->rows = NULL;
    sl->count = 0;
}

/* Listen neu aufbauen: Text des Dokuments lesen, durchsuchen, anzeigen. */
static void Refresh(struct AvibeSymList *sl, struct AvibeDocument *doc)
{
    ULONG lines = 0, i, kind, total = 0, found = 0;
    ULONG counts[AVIBE_SYMLIST_KINDS] = { 0, 0, 0 };
    STRPTR text;
    char message[160];

    ClearLists(sl);
    sl->doc = doc;
    sl->docRevision = doc->textRevision;
    sl->docLanguage = doc->language;
    sl->valid = TRUE;

    if (!AvibeSyntaxSymbolsAvailable())
    {
        SetSummary(sl, MSG(MSG_AVIBE_LIBRARY_1_2_MISSING));
        return;
    }
    if (doc->language == AVIBE_LANG_NONE)
    {
        SetSummary(sl, MSG(MSG_NO_SYNTAX_LANGUAGE));
        return;
    }

    get(doc->editor, MUIA_AvibeEditor_Prop_Entries, &lines);
    if (lines > AVIBE_SYMLIST_MAX_LINES)
    {
        SetSummary(sl, MSG(MSG_FILE_TOO_LARGE_FOR_THE));
        return;
    }

    text = AvibeEditorExportText(doc->editor);
    if (text == NULL)
    {
        SetSummary(sl, MSG(MSG_TEXT_NOT_READABLE));
        return;
    }

    sl->syms = (struct AvibeSymbol *)AllocVecTags(
        sizeof(struct AvibeSymbol) * AVIBE_SYMLIST_MAX,
        AVT_Type, MEMF_PRIVATE, TAG_DONE);
    if (sl->syms == NULL)
    {
        FreeVec(text);
        SetSummary(sl, MSG(MSG_NOT_ENOUGH_MEMORY_2));
        return;
    }

    total = AvibeSyntaxScanSymbols(doc->language, text, (ULONG)strlen(text),
                                   sl->syms, AVIBE_SYMLIST_MAX, &found);
    FreeVec(text);
    sl->count = found;

    for (i = 0; i < found; i++)
    {
        kind = sl->syms[i].kind;
        if (kind >= 1 && kind <= AVIBE_SYMLIST_KINDS)
            counts[kind - 1]++;
    }

    sl->rows = (char *)AllocVecTags((found + 1) * AVIBE_SYMLIST_ROWLEN,
                                    AVT_Type, MEMF_PRIVATE, TAG_DONE);
    for (kind = 0; kind < AVIBE_SYMLIST_KINDS; kind++)
        sl->index[kind] = (ULONG *)AllocVecTags((counts[kind] + 1) * sizeof(ULONG),
                                                AVT_Type, MEMF_PRIVATE, TAG_DONE);
    if (sl->rows == NULL || sl->index[0] == NULL || sl->index[1] == NULL ||
        sl->index[2] == NULL)
    {
        ClearLists(sl);
        SetSummary(sl, MSG(MSG_NOT_ENOUGH_MEMORY_2));
        return;
    }

    for (kind = 0; kind < AVIBE_SYMLIST_KINDS; kind++)
        set(sl->lists[kind], MUIA_NList_Quiet, TRUE);

    for (i = 0; i < found; i++)
    {
        struct AvibeSymbol *sym = &sl->syms[i];
        char *row = sl->rows + i * AVIBE_SYMLIST_ROWLEN;

        if (sym->kind < 1 || sym->kind > AVIBE_SYMLIST_KINDS)
            continue;
        kind = sym->kind - 1;

        if (sym->kind == AVIBE_SYM_STRING)
            snprintf(row, AVIBE_SYMLIST_ROWLEN, "\"%s\"  (%lu)", sym->name,
                     (unsigned long)sym->line);
        else
            snprintf(row, AVIBE_SYMLIST_ROWLEN, "%s  (%lu)", sym->name,
                     (unsigned long)sym->line);

        sl->index[kind][sl->indexCount[kind]++] = i;
        DoMethod(sl->lists[kind], MUIM_NList_InsertSingle, row,
                 MUIV_NList_Insert_Bottom);
    }

    for (kind = 0; kind < AVIBE_SYMLIST_KINDS; kind++)
        set(sl->lists[kind], MUIA_NList_Quiet, FALSE);

    snprintf(message, sizeof(message), MSG(MSG_LU_FN_LU_STR_LU),
             (unsigned long)counts[0], (unsigned long)counts[1],
             (unsigned long)counts[2],
             total > found ? MSG(MSG_LIST_TRUNCATED) : "");
    SetSummary(sl, message);
}

/* Listen leeren, wenn kein Dokument offen ist. */
static void ShowNothing(struct AvibeSymList *sl)
{
    ClearLists(sl);
    sl->doc = NULL;
    sl->valid = FALSE;
    sl->pending = FALSE;
    SetSummary(sl, "");
}

void AvibeSymListPoll(struct AvibeSymList *sl, struct AvibeWorkspace *ws)
{
    struct AvibeDocument *doc = AvibeWorkspaceActiveDocument(ws);
    BOOL switched;

    if (sl->lists[0] == NULL)
        return;

    if (doc == NULL || doc->editor == NULL)
    {
        if (sl->valid)
            ShowNothing(sl);
        return;
    }

    switched = !sl->valid || doc != sl->doc || doc->language != sl->docLanguage;

    if (!switched && doc->textRevision == sl->docRevision)
    {
        sl->pending = FALSE;
        return;
    }

    /* Bei Textaenderungen erst nach einer Pause lesen (Tippen nicht bremsen);
       beim Wechsel von Dokument oder Sprache sofort. */
    if (!switched && sl->debounceOpen)
    {
        if (!sl->pending || doc->textRevision != sl->seenRevision)
        {
            sl->pending = TRUE;
            sl->seenRevision = doc->textRevision;
            AvibeDebounceRestart(&sl->debounce, AVIBE_SYMLIST_DELAY_US);
            return;
        }
        if (!AvibeDebounceElapsed(&sl->debounce, ~0UL))
            return;
    }

    sl->pending = FALSE;
    Refresh(sl, doc);
}

BOOL AvibeSymListHandle(struct AvibeSymList *sl, struct AvibeWorkspace *ws,
                        LONG returnID)
{
    ULONG kind, row = 0, entry;
    struct AvibeDocument *doc = AvibeWorkspaceActiveDocument(ws);
    ULONG folded = 0;

    if (returnID < AVIBE_ID_SYMLIST_FUNC ||
        returnID >= AVIBE_ID_SYMLIST_FUNC + (LONG)AVIBE_SYMLIST_KINDS)
        return FALSE;

    kind = (ULONG)(returnID - AVIBE_ID_SYMLIST_FUNC);

    /* Die Listen gehoeren zum aktiven Dokument; sonst nicht springen. */
    if (doc == NULL || doc != sl->doc || sl->index[kind] == NULL)
        return TRUE;

    GetAttr(MUIA_NList_Active, sl->lists[kind], &row);
    if ((LONG)row < 0 || row >= sl->indexCount[kind])
        return TRUE;

    entry = sl->index[kind][row];
    if (entry >= sl->count)
        return TRUE;

    /* Eingeklappte Bloecke aufklappen, damit die Zeile sichtbar ist. */
    GetAttr(MUIA_AvibeEditor_FoldedBlocks, doc->editor, &folded);
    if (folded > 0)
        DoMethod(doc->editor, MUIM_AvibeEditor_UnfoldAll);

    AvibeNavRemember(ws);           /* Stelle vor dem Sprung fuer "Zurueck" merken */
    set(doc->editor, MUIA_AvibeEditor_CursorY, sl->syms[entry].line - 1);
    set(doc->editor, MUIA_AvibeEditor_CursorX, sl->syms[entry].column);

    /* Tastatur wieder in den Editor. */
    set(ws->window, MUIA_Window_ActiveObject, (ULONG)doc->editor);
    return TRUE;
}

ULONG AvibeSymListSignalMask(const struct AvibeSymList *sl)
{
    if (!sl->debounceOpen)
        return 0;
    return AvibeDebounceSignalMask(&sl->debounce);
}

void AvibeSymListFree(struct AvibeSymList *sl)
{
    ULONG i;

    if (sl->debounceOpen)
        AvibeDebounceClose(&sl->debounce);
    sl->debounceOpen = FALSE;

    if (sl->syms != NULL)
        FreeVec(sl->syms);
    if (sl->rows != NULL)
        FreeVec(sl->rows);
    for (i = 0; i < AVIBE_SYMLIST_KINDS; i++)
        if (sl->index[i] != NULL)
            FreeVec(sl->index[i]);
    sl->syms = NULL;
    sl->rows = NULL;
    for (i = 0; i < AVIBE_SYMLIST_KINDS; i++)
        sl->index[i] = NULL;
}
