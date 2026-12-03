/*
 * Nachschlagen (siehe avibe_lookup.h).
 */

#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <exec/exectags.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "avibe_editcmd.h"
#include "avibe_editor.h"
#include "avibe_file.h"
#include "avibe_lookup.h"
#include "avibe_nav.h"
#include "avibe_locale.h"
#include "avibe_log.h"
#include "avibe_msg.h"
#include "avibe_prefs.h"
#include "avibe_toolchain.h"
#include "avibe_ui_state.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"

#define LOOKUP_MAX_FILES     30000UL
#define LOOKUP_MAX_FILESIZE  (2UL * 1024UL * 1024UL)
#define LOOKUP_MAX_DEPTH     8
#define LOOKUP_MAX_HITS      32

void AvibeLookupInit(struct AvibeLookup *lk)
{
    memset(lk, 0, sizeof(*lk));
    AvibeDefIndexInit(&lk->sdk);
    AvibeDefIndexInit(&lk->doc);
}

void AvibeLookupAttach(struct AvibeLookup *lk, Object *app)
{
    lk->app = app;
}

void AvibeLookupFree(struct AvibeLookup *lk)
{
    AvibeDefIndexFree(&lk->sdk);
    AvibeDefIndexFree(&lk->doc);
    free(lk->infoBuffer);
    lk->infoBuffer = NULL;
}

/* ---------------------------------------------------------------- Textfenster */

Object *AvibeLookupCreateInfoWindow(struct AvibeLookup *lk)
{
    Object *window, *text, *closeButton;

    window = WindowObject,
        MUIA_Window_Title, MSG(MSG_LOOKUP_TITLE),
        MUIA_Window_ID, 0x4C4B494E /* 'LKIN' */,
        MUIA_Window_Width, MUIV_Window_Width_Visible(60),
        MUIA_Window_Height, MUIV_Window_Height_Visible(60),
        WindowContents, VGroup,
            Child, ListviewObject,
                MUIA_Listview_Input, FALSE,
                MUIA_Listview_List, text = FloattextObject,
                    ReadListFrame,
                    MUIA_Floattext_Text, "",
                    MUIA_Floattext_TabSize, 8,
                End,
            End,
            Child, closeButton = SimpleButton(MSG(MSG_CLOSE)),
        End,
    End;

    if (window == NULL || text == NULL || closeButton == NULL)
    {
        if (window != NULL)
            MUI_DisposeObject(window);
        return NULL;
    }
    lk->infoWindow = window;
    lk->infoText = text;
    DoMethod(closeButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_INFO_CLOSE);
    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_INFO_CLOSE);
    return window;
}

void AvibeLookupShowText(struct AvibeLookup *lk, CONST_STRPTR title, CONST_STRPTR text)
{
    char *copy;

    if (lk->infoWindow == NULL)
        return;
    copy = (char *)malloc(strlen(text) + 1);
    if (copy == NULL)
        return;
    strcpy(copy, text);

    set(lk->infoWindow, MUIA_Window_Title, title);
    set(lk->infoText, MUIA_Floattext_Text, copy);
    free(lk->infoBuffer);               /* das Fenster hat den alten Text nicht mehr noetig */
    lk->infoBuffer = copy;
    set(lk->infoWindow, MUIA_Window_Open, TRUE);
    IDoMethod(lk->infoWindow, MUIM_Window_ToFront);
}

/* ---------------------------------------------------------- Dateien einlesen */

struct ScanState
{
    struct AvibeDefIndex *idx;
    ULONG files;
    BOOL docs;
};

static BOOL HasExtension(const char *name, BOOL docs)
{
    const char *dot = strrchr(name, '.');

    if (dot == NULL)
        return FALSE;
    dot++;
    if (docs)
        return strcasecmp(dot, "doc") == 0;
    return strcasecmp(dot, "h") == 0 || strcasecmp(dot, "c") == 0 ||
           strcasecmp(dot, "hpp") == 0 || strcasecmp(dot, "cpp") == 0 ||
           strcasecmp(dot, "inc") == 0;
}

static void ScanFolder(struct ScanState *st, const char *folder, int depth)
{
    APTR context;
    struct ExamineData *data;
    char **subdirs = NULL;
    ULONG subCount = 0, subCap = 0, i;

    if (depth > LOOKUP_MAX_DEPTH)
        return;
    context = ObtainDirContextTags(EX_StringNameInput, folder,
                                   EX_DataFields, EXF_NAME | EXF_TYPE | EXF_SIZE,
                                   TAG_DONE);
    if (context == NULL)
        return;

    while ((data = ExamineDir(context)) != NULL && st->files < LOOKUP_MAX_FILES)
    {
        char path[AVIBE_PROJECT_PATHLEN];

        if (EXD_IS_DIRECTORY(data))
        {
            if (subCount == subCap)
            {
                ULONG cap = subCap ? subCap * 2 : 16;
                char **grown = (char **)realloc(subdirs, cap * sizeof(char *));

                if (grown == NULL)
                    continue;
                subdirs = grown;
                subCap = cap;
            }
            snprintf(path, sizeof(path), "%s", folder);
            if (AddPart(path, data->Name, sizeof(path)))
            {
                subdirs[subCount] = (char *)malloc(strlen(path) + 1);
                if (subdirs[subCount] != NULL)
                    strcpy(subdirs[subCount++], path);
            }
        }
        else if (EXD_IS_FILE(data) && data->FileSize <= LOOKUP_MAX_FILESIZE &&
                 HasExtension(data->Name, st->docs))
        {
            STRPTR contents = NULL;
            ULONG length = 0;
            LONG err = 0;

            snprintf(path, sizeof(path), "%s", folder);
            if (AddPart(path, data->Name, sizeof(path)) &&
                AvibeFileRead(path, &contents, &length, &err))
            {
                ULONG f = AvibeDefIndexAddFile(st->idx, path);

                if (f != (ULONG)-1)
                {
                    if (st->docs)
                        AvibeDefIndexScanDoc(st->idx, f, contents, length);
                    else
                        AvibeDefIndexScan(st->idx, f, contents, length);
                }
                AvibeFileFree(contents);
                st->files++;
            }
        }
    }
    ReleaseDirContext(context);

    for (i = 0; i < subCount; i++)
    {
        ScanFolder(st, subdirs[i], depth + 1);
        free(subdirs[i]);
    }
    free(subdirs);
}

static void BuildProject(struct AvibeDefIndex *idx, const char *dir)
{
    struct ScanState st;

    st.idx = idx;
    st.files = 0;
    st.docs = FALSE;
    if (dir != NULL && dir[0] != '\0')
        ScanFolder(&st, dir, 0);
}

static void BuildSdk(struct AvibeLookup *lk)
{
    static const char *const candidates[] = {
        "SDK:Include/include_h", "SDK:local/newlib/include", "SDK:include", NULL
    };
    struct ScanState st;
    const struct AvibeToolchain *tc = AvibePrefsToolchain();
    int i;

    st.idx = &lk->sdk;
    st.files = 0;
    st.docs = FALSE;

    if (tc != NULL && tc->incDir[0] != '\0')
        ScanFolder(&st, tc->incDir, 0);
    for (i = 0; candidates[i] != NULL; i++)
        if (AvibeFileExists(candidates[i]))
            ScanFolder(&st, candidates[i], 0);
    lk->sdkBuilt = TRUE;
    AvibeLogEvent("LOOKUP: SDK-Dateien gelesen", st.files);
}

static void BuildDocs(struct AvibeLookup *lk)
{
    static const char *const candidates[] = {
        "SDK:Documentation/AutoDocs", "SDK:Documentation/Autodocs",
        "SDK:Documentation/autodocs", "SDK:Autodocs", "SDK:AutoDocs",
        "SDK:Docs/AutoDocs", "SDK:Documentation", NULL
    };
    struct ScanState st;
    char env[320];
    int i;

    st.idx = &lk->doc;
    st.files = 0;
    st.docs = TRUE;
    lk->docDir[0] = '\0';

    if (GetVar("AvibeAutodocDir", env, sizeof(env), 0) > 0 && env[0] != '\0')
    {
        snprintf(lk->docDir, sizeof(lk->docDir), "%s", env);
        ScanFolder(&st, env, 0);
    }
    else
    {
        for (i = 0; candidates[i] != NULL; i++)
            if (AvibeFileExists(candidates[i]))
            {
                snprintf(lk->docDir, sizeof(lk->docDir), "%s", candidates[i]);
                ScanFolder(&st, candidates[i], 0);
                break;
            }
    }
    if (lk->docDir[0] == '\0')
        snprintf(lk->docDir, sizeof(lk->docDir), "SDK:Documentation/AutoDocs");
    lk->docBuilt = TRUE;
    AvibeLogEvent("LOOKUP: AutoDoc-Dateien gelesen", st.files);
}

/* ---------------------------------------------------------------- Definition */

struct Hit
{
    const struct AvibeDefIndex *idx;
    const struct AvibeDefEntry *entry;
};

static ULONG CollectHits(const struct AvibeDefIndex *first, const struct AvibeDefIndex *second,
                         const char *name, struct Hit *hits, ULONG max)
{
    const struct AvibeDefEntry *found[LOOKUP_MAX_HITS];
    ULONG n = 0, count, i;
    const struct AvibeDefIndex *list[2];
    int k;

    list[0] = first;
    list[1] = second;
    for (k = 0; k < 2; k++)
    {
        if (list[k] == NULL)
            continue;
        /* Typ- und Makrodefinitionen vor Prototypen. */
        count = AvibeDefIndexFind(list[k], name, found, LOOKUP_MAX_HITS);
        {
            int pass;

            for (pass = 0; pass < 2; pass++)
                for (i = 0; i < count && n < max; i++)
                {
                    BOOL proto = found[i]->kind == AVIBE_DEF_FUNCTION;

                    if ((pass == 0) != proto)
                    {
                        hits[n].idx = list[k];
                        hits[n].entry = found[i];
                        n++;
                    }
                }
        }
    }
    return n;
}

void AvibeLookupDefinition(struct AvibeLookup *lk, struct AvibeWorkspace *ws,
                           struct AvibeProject *project)
{
    Object *editor = AvibeWorkspaceActiveEditor(ws);
    static struct AvibeDefIndex local;   /* 32 KB: nicht auf den Stack */
    struct Hit hits[2 * LOOKUP_MAX_HITS];
    char word[AVIBE_DEF_NAMELEN];
    char message[AVIBE_DEF_NAMELEN + 96];
    ULONG n, pick;
    const char *path;

    if (editor == NULL)
        return;
    if (!AvibeEditWordAtCursor(editor, word, sizeof(word)))
    {
        AvibeUiShowMessage(lk->app, NULL, MSG(MSG_LOOKUP_TITLE), MSG(MSG_LOOKUP_NO_WORD));
        return;
    }

    if (!lk->sdkBuilt)
    {
        set(lk->app, MUIA_Application_Sleep, TRUE);
        BuildSdk(lk);
        set(lk->app, MUIA_Application_Sleep, FALSE);
    }

    /* Projektdateien jedes Mal neu lesen: kleiner und immer aktuell. */
    AvibeDefIndexInit(&local);
    BuildProject(&local, project != NULL ? project->dir : NULL);

    n = CollectHits(&local, &lk->sdk, word, hits, 2 * LOOKUP_MAX_HITS);
    if (n == 0)
    {
        snprintf(message, sizeof(message), MSG(MSG_LOOKUP_NOT_FOUND), word);
        AvibeUiShowMessage(lk->app, NULL, MSG(MSG_LOOKUP_TITLE), message);
        AvibeDefIndexFree(&local);
        return;
    }

    if (strcmp(word, lk->lastWord) == 0)
        pick = (lk->lastHit + 1) % n;
    else
        pick = 0;
    snprintf(lk->lastWord, sizeof(lk->lastWord), "%s", word);
    lk->lastHit = pick;

    path = AvibeDefIndexFilePath(hits[pick].idx, hits[pick].entry->file);
    if (path != NULL)
    {
        char copy[AVIBE_PROJECT_PATHLEN];
        ULONG line = hits[pick].entry->line;

        snprintf(copy, sizeof(copy), "%s", path);
        AvibeDefIndexFree(&local);          /* path zeigt in local: vorher kopiert */
        AvibeNavRemember(ws);               /* Stelle merken, damit Zurueck sie findet */
        if (AvibeWorkspaceOpenPath(ws, copy, TRUE))
        {
            Object *target = AvibeWorkspaceActiveEditor(ws);

            AvibeEditGotoLine(target, line);
            if (ws->window != NULL && target != NULL)
                set(ws->window, MUIA_Window_ActiveObject, target);
        }
    }
    else
        AvibeDefIndexFree(&local);
}

/* ------------------------------------------------------------------ AutoDoc */

void AvibeLookupAutodoc(struct AvibeLookup *lk, struct AvibeWorkspace *ws)
{
    Object *editor = AvibeWorkspaceActiveEditor(ws);
    const struct AvibeDefEntry *hits[4];
    char word[AVIBE_DEF_NAMELEN];
    char message[AVIBE_DEF_NAMELEN + 400];
    STRPTR contents = NULL;
    ULONG length = 0, n, line, pos;
    LONG err = 0;
    const char *path;
    char *p, *end;

    if (editor == NULL)
        return;
    if (!AvibeEditWordAtCursor(editor, word, sizeof(word)))
    {
        AvibeUiShowMessage(lk->app, NULL, MSG(MSG_LOOKUP_TITLE), MSG(MSG_LOOKUP_NO_WORD));
        return;
    }
    if (!lk->docBuilt)
    {
        set(lk->app, MUIA_Application_Sleep, TRUE);
        BuildDocs(lk);
        set(lk->app, MUIA_Application_Sleep, FALSE);
    }

    n = AvibeDefIndexFind(&lk->doc, word, hits, 4);
    if (n == 0)
    {
        snprintf(message, sizeof(message), MSG(MSG_LOOKUP_NO_DOC), word, lk->docDir);
        AvibeUiShowMessage(lk->app, NULL, MSG(MSG_LOOKUP_TITLE), message);
        return;
    }

    path = AvibeDefIndexFilePath(&lk->doc, hits[0]->file);
    if (path == NULL || !AvibeFileRead(path, &contents, &length, &err))
        return;

    /* Zeile hits[0]->line finden, Text bis zum Seitenvorschub oder Dateiende. */
    p = contents;
    for (line = 1; line < hits[0]->line && p < contents + length; line++)
    {
        char *nl = memchr(p, '\n', (size_t)(contents + length - p));

        if (nl == NULL)
        {
            p = contents + length;
            break;
        }
        p = nl + 1;
    }
    if (p < contents + length && *p == '\f')
        p++;
    end = p;
    while (end < contents + length && *end != '\f')
        end++;
    pos = (ULONG)(end - p);
    {
        char *piece = (char *)malloc(pos + 1);

        if (piece != NULL)
        {
            memcpy(piece, p, pos);
            piece[pos] = '\0';
            AvibeLookupShowText(lk, word, piece);
            free(piece);
        }
    }
    AvibeFileFree(contents);
}

/* ---------------------------------------------------------- Vervollstaendigung */

Object *AvibeLookupCreateCompleteWindow(struct AvibeLookup *lk)
{
    Object *window, *list, *insertButton, *cancelButton;

    window = WindowObject,
        MUIA_Window_Title, MSG(MSG_COMPLETE_TITLE),
        MUIA_Window_ID, 0x4C4B434D /* 'LKCM' */,
        MUIA_Window_Width, MUIV_Window_Width_Visible(30),
        MUIA_Window_Height, MUIV_Window_Height_Visible(50),
        WindowContents, VGroup,
            Child, ListviewObject,
                MUIA_Listview_DoubleClick, TRUE,
                MUIA_Listview_List, list = ListObject,
                    InputListFrame,
                    MUIA_List_ConstructHook, MUIV_List_ConstructHook_String,
                    MUIA_List_DestructHook, MUIV_List_DestructHook_String,
                End,
            End,
            Child, HGroup,
                Child, insertButton = SimpleButton(MSG(MSG_INSERT)),
                Child, cancelButton = SimpleButton(MSG(MSG_CANCEL)),
            End,
        End,
    End;

    if (window == NULL || list == NULL || insertButton == NULL || cancelButton == NULL)
    {
        if (window != NULL)
            MUI_DisposeObject(window);
        return NULL;
    }
    lk->completeWindow = window;
    lk->completeList = list;
    DoMethod(list, MUIM_Notify, MUIA_Listview_DoubleClick, TRUE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_COMPLETE_PICK);
    DoMethod(insertButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_COMPLETE_PICK);
    DoMethod(cancelButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_COMPLETE_CANCEL);
    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_COMPLETE_CANCEL);
    return window;
}

static int CompareNames(const void *a, const void *b)
{
    return strcmp((const char *)a, (const char *)b);
}

void AvibeLookupComplete(struct AvibeLookup *lk, struct AvibeWorkspace *ws,
                         struct AvibeProject *project)
{
    Object *editor = AvibeWorkspaceActiveEditor(ws);
    static char names[AVIBE_COMPLETE_MAX * 3][AVIBE_DEF_NAMELEN];
    static struct AvibeDefIndex words, local;   /* je 32 KB: nicht auf den Stack */
    char prefix[AVIBE_DEF_NAMELEN];
    char message[AVIBE_DEF_NAMELEN + 96];
    ULONG total = 0, n, i, w, plen;
    ULONG d;

    if (editor == NULL)
        return;
    if (!AvibeEditPrefixAtCursor(editor, prefix, sizeof(prefix)))
    {
        AvibeUiShowMessage(lk->app, NULL, MSG(MSG_COMPLETE_TITLE), MSG(MSG_LOOKUP_NO_WORD));
        return;
    }
    plen = (ULONG)strlen(prefix);

    if (!lk->sdkBuilt)
    {
        set(lk->app, MUIA_Application_Sleep, TRUE);
        BuildSdk(lk);
        set(lk->app, MUIA_Application_Sleep, FALSE);
    }

    /* Woerter aller offenen Dokumente. */
    AvibeDefIndexInit(&words);
    {
        ULONG f = AvibeDefIndexAddFile(&words, "documents");

        for (d = 0; d < ws->count; d++)
        {
            STRPTR text = AvibeEditorExportText(ws->docs[d]->editor);

            if (text != NULL)
            {
                AvibeDefIndexAddWords(&words, f, text, (ULONG)strlen(text), plen + 1, 50000);
                FreeVec(text);
            }
        }
    }
    n = AvibeDefIndexComplete(&words, prefix, names + total, AVIBE_COMPLETE_MAX);
    total += n;
    AvibeDefIndexFree(&words);

    AvibeDefIndexInit(&local);
    BuildProject(&local, project != NULL ? project->dir : NULL);
    n = AvibeDefIndexComplete(&local, prefix, names + total, AVIBE_COMPLETE_MAX);
    total += n;
    AvibeDefIndexFree(&local);

    n = AvibeDefIndexComplete(&lk->sdk, prefix, names + total, AVIBE_COMPLETE_MAX);
    total += n;

    qsort(names, total, AVIBE_DEF_NAMELEN, CompareNames);
    for (i = 0, w = 0; i < total; i++)
        if (w == 0 || strcmp(names[w - 1], names[i]) != 0)
        {
            if (w != i)
                strcpy(names[w], names[i]);
            w++;
        }
    total = w;
    if (total > AVIBE_COMPLETE_MAX)
        total = AVIBE_COMPLETE_MAX;

    if (total == 0)
    {
        snprintf(message, sizeof(message), MSG(MSG_COMPLETE_NONE), prefix);
        AvibeUiShowMessage(lk->app, NULL, MSG(MSG_COMPLETE_TITLE), message);
        return;
    }
    if (total == 1)
    {
        AvibeEditInsertText(editor, names[0] + plen);
        return;
    }

    /* Gemeinsamen Anfang aller Vorschlaege gleich einsetzen. */
    {
        ULONG common = (ULONG)strlen(names[0]);

        for (i = 1; i < total; i++)
        {
            ULONG k = 0;

            while (k < common && names[i][k] == names[0][k])
                k++;
            common = k;
        }
        if (common > plen)
        {
            char extra[AVIBE_DEF_NAMELEN];

            memcpy(extra, names[0] + plen, common - plen);
            extra[common - plen] = '\0';
            AvibeEditInsertText(editor, extra);
            snprintf(prefix, sizeof(prefix), "%.*s", (int)common, names[0]);
            plen = common;
        }
    }

    snprintf(lk->prefix, sizeof(lk->prefix), "%s", prefix);
    lk->completeEditor = editor;
    DoMethod(lk->completeList, MUIM_List_Clear);
    set(lk->completeList, MUIA_List_Quiet, TRUE);
    for (i = 0; i < total; i++)
        DoMethod(lk->completeList, MUIM_List_InsertSingle, names[i], MUIV_List_Insert_Bottom);
    set(lk->completeList, MUIA_List_Quiet, FALSE);
    set(lk->completeList, MUIA_List_Active, 0);
    set(lk->completeWindow, MUIA_Window_Open, TRUE);
    IDoMethod(lk->completeWindow, MUIM_Window_ToFront);
}

BOOL AvibeLookupHandle(struct AvibeLookup *lk, struct AvibeWorkspace *ws, LONG returnID)
{
    if (returnID == AVIBE_ID_INFO_CLOSE)
    {
        set(lk->infoWindow, MUIA_Window_Open, FALSE);
        return TRUE;
    }
    if (returnID == AVIBE_ID_COMPLETE_PICK || returnID == AVIBE_ID_COMPLETE_CANCEL)
    {
        if (returnID == AVIBE_ID_COMPLETE_PICK)
        {
            STRPTR entry = NULL;

            DoMethod(lk->completeList, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, &entry);
            if (entry != NULL && AvibeWorkspaceActiveEditor(ws) == lk->completeEditor &&
                strlen(entry) >= strlen(lk->prefix))
                AvibeEditInsertText(lk->completeEditor, entry + strlen(lk->prefix));
        }
        set(lk->completeWindow, MUIA_Window_Open, FALSE);
        if (lk->completeEditor != NULL && ws->window != NULL)
            set(ws->window, MUIA_Window_ActiveObject, lk->completeEditor);
        return TRUE;
    }
    return FALSE;
}

#pragma GCC diagnostic pop
