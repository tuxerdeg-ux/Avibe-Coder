/*
 * Build-Reiter (siehe avibe_build.h).
 */

#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <exec/memory.h>
#include <exec/exectags.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>
#include <mui/TextEditor_mcc.h>
#include <mui/NList_mcc.h>
#include <mui/NListview_mcc.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <stdio.h>
#include <string.h>

#include "avibe_build.h"
#include "avibe_document.h"
#include "avibe_log.h"
#include "avibe_runner.h"
#include "avibe_ui_state.h"
#include "avibe_workspace.h"

/* NList-Steuerzeichen vor Fehler- und Warnzeilen (ESC P[RRGGBB] = Farbe,
   ESC b = fett). Leer lassen = alle Zeilen gleich. */
#define AVIBE_BUILD_STYLE_ERROR   "\33P[FF4040]\33b"
#define AVIBE_BUILD_STYLE_WARNING "\33P[D0A000]"
#define AVIBE_BUILD_STYLE_NOTE    "\33P[6090D0]"

BOOL AvibeBuildInit(struct AvibeBuild *build)
{
    memset(build, 0, sizeof(*build));
    build->sigBit = -1;
    build->mainTask = FindTask(NULL);
    build->sigBit = AllocSignal(-1);
    if (build->sigBit < 0)
        return FALSE;

    build->lines = (char **)AllocVecTags(
        AVIBE_BUILD_MAXROWS * sizeof(char *), AVT_Type, MEMF_PRIVATE,
        AVT_ClearWithValue, 0, TAG_DONE);
    build->rowLocation = (LONG *)AllocVecTags(
        AVIBE_BUILD_MAXROWS * sizeof(LONG), AVT_Type, MEMF_PRIVATE,
        AVT_ClearWithValue, 0, TAG_DONE);
    build->locations = (struct AvibeBuildLocation *)AllocVecTags(
        AVIBE_BUILD_MAXLOCS * sizeof(struct AvibeBuildLocation),
        AVT_Type, MEMF_PRIVATE, AVT_ClearWithValue, 0, TAG_DONE);
    if (build->lines == NULL || build->rowLocation == NULL ||
        build->locations == NULL)
    {
        build->ready = TRUE;        /* AvibeBuildFree gibt alles frei */
        AvibeBuildFree(build);
        return FALSE;
    }

    snprintf(build->summaryText, sizeof(build->summaryText), "Bereit");
    build->ready = TRUE;
    return TRUE;
}

Object *AvibeBuildCreateLayout(struct AvibeBuild *build)
{
    Object *summary, *list, *view, *run, *clean, *stop, *clear, *layout;

    summary = TextObject,
        MUIA_Text_Contents, build->summaryText,
        MUIA_Weight, 0,
    End;

    view = NListviewObject,
        MUIA_NListview_NList, list = NListObject,
            MUIA_NList_Format, "",
            MUIA_NList_Title, FALSE,
        End,
        MUIA_Weight, 100,
    End;

    layout = VGroup,
        Child, HGroup,
            Child, run = SimpleButton("Bauen"),
            Child, clean = SimpleButton("Aufraeumen"),
            Child, stop = SimpleButton("Stopp"),
            Child, clear = SimpleButton("Leeren"),
            Child, summary,
        End,
        Child, view,
    End;

    if (layout == NULL || summary == NULL || list == NULL || view == NULL ||
        run == NULL || clean == NULL || stop == NULL || clear == NULL)
    {
        if (layout != NULL)
            MUI_DisposeObject(layout);
        return NULL;
    }

    build->summary = summary;
    build->list = list;
    build->runButton = run;
    build->cleanButton = clean;
    build->stopButton = stop;
    build->clearButton = clear;
    return layout;
}

void AvibeBuildAttach(struct AvibeBuild *build, Object *app)
{
    build->app = app;
    if (build->list == NULL)
        return;

    DoMethod(build->runButton, MUIM_Notify, MUIA_Pressed, FALSE, app, 2,
             MUIM_Application_ReturnID, AVIBE_ID_BUILD_RUN);
    DoMethod(build->cleanButton, MUIM_Notify, MUIA_Pressed, FALSE, app, 2,
             MUIM_Application_ReturnID, AVIBE_ID_BUILD_CLEAN);
    DoMethod(build->stopButton, MUIM_Notify, MUIA_Pressed, FALSE, app, 2,
             MUIM_Application_ReturnID, AVIBE_ID_BUILD_STOP);
    DoMethod(build->clearButton, MUIM_Notify, MUIA_Pressed, FALSE, app, 2,
             MUIM_Application_ReturnID, AVIBE_ID_BUILD_CLEAR);
    DoMethod(build->list, MUIM_Notify, MUIA_NList_DoubleClick,
             MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
             AVIBE_ID_BUILD_JUMP);
    set(build->stopButton, MUIA_Disabled, TRUE);
}

ULONG AvibeBuildSignalMask(const struct AvibeBuild *build)
{
    return (build->ready && build->sigBit >= 0) ? (1UL << build->sigBit) : 0;
}

BOOL AvibeBuildIsRunning(const struct AvibeBuild *build)
{
    return build->run != NULL;
}

static void SetSummary(struct AvibeBuild *build, const char *text)
{
    snprintf(build->summaryText, sizeof(build->summaryText), "%s", text);
    set(build->summary, MUIA_Text_Contents, build->summaryText);
}

static void ClearRows(struct AvibeBuild *build)
{
    ULONG i;

    if (build->list != NULL)
        DoMethod(build->list, MUIM_NList_Clear);
    for (i = 0; i < build->rows; i++)
    {
        if (build->lines[i] != NULL)
            FreeVec(build->lines[i]);
        build->lines[i] = NULL;
        build->rowLocation[i] = -1;
    }
    build->rows = 0;
    build->locationCount = 0;
    build->truncated = FALSE;
}

/* Eine fertige Zeile auswerten und in die Liste einfuegen. */
static void AddLine(struct AvibeBuild *build, const char *text)
{
    struct AvibeBuildMessage message;
    ULONG kind = AvibeBuildParseLine(text, &message);
    const char *style = "";
    char *copy;
    size_t length;

    if (kind == AVIBE_BUILD_ERROR)
    {
        build->errors++;
        style = AVIBE_BUILD_STYLE_ERROR;
    }
    else if (kind == AVIBE_BUILD_WARNING)
    {
        build->warnings++;
        style = AVIBE_BUILD_STYLE_WARNING;
    }
    else if (kind == AVIBE_BUILD_NOTE)
        style = AVIBE_BUILD_STYLE_NOTE;

    if (build->rows >= AVIBE_BUILD_MAXROWS)
    {
        build->truncated = TRUE;
        return;
    }

    length = strlen(style) + strlen(text) + 1;
    copy = (char *)AllocVecTags((ULONG)length, AVT_Type, MEMF_PRIVATE,
                                TAG_DONE);
    if (copy == NULL)
        return;
    snprintf(copy, length, "%s%s", style, text);

    build->lines[build->rows] = copy;
    build->rowLocation[build->rows] = -1;
    if (message.hasLocation && build->locationCount < AVIBE_BUILD_MAXLOCS)
    {
        struct AvibeBuildLocation *loc =
            &build->locations[build->locationCount];

        snprintf(loc->file, sizeof(loc->file), "%s", message.file);
        loc->line = message.line;
        loc->column = message.column;
        build->rowLocation[build->rows] = (LONG)build->locationCount;
        build->locationCount++;
    }
    DoMethod(build->list, MUIM_NList_InsertSingle, copy,
             MUIV_NList_Insert_Bottom);
    build->rows++;
}

/* Rohdaten in Zeilen zerlegen (CSI-Folgen und CR entfallen, Tab = 4 Blanks). */
static void FeedBytes(struct AvibeBuild *build, const UBYTE *data, ULONG count)
{
    ULONG i;

    for (i = 0; i < count; i++)
    {
        UBYTE c = data[i];

        switch (build->escState)
        {
            case 1:
                build->escState = (c == '[') ? 2 : 0;
                continue;
            case 2:
                if (c >= 0x40 && c <= 0x7E)
                    build->escState = 0;
                continue;
        }

        if (c == 0x1B)
            build->escState = 1;
        else if (c == 0x9B)
            build->escState = 2;
        else if (c == '\n')
        {
            build->partial[build->partialLength] = '\0';
            AddLine(build, build->partial);
            build->partialLength = 0;
        }
        else if (c == '\r' || c < 0x09 || (c >= 0x0A && c < 0x20) || c == 0x7F)
            continue;
        else
        {
            const char *piece = "";
            char single[2];
            ULONG k, n;

            if (c == '\t')
                piece = "    ";
            else
            {
                single[0] = (char)c;
                single[1] = '\0';
                piece = single;
            }
            n = (ULONG)strlen(piece);
            for (k = 0; k < n; k++)
                if (build->partialLength + 1 < sizeof(build->partial))
                    build->partial[build->partialLength++] = piece[k];
        }
    }
}

static void FinishLine(struct AvibeBuild *build)
{
    if (build->partialLength > 0)
    {
        build->partial[build->partialLength] = '\0';
        AddLine(build, build->partial);
        build->partialLength = 0;
    }
}

void AvibeBuildPoll(struct AvibeBuild *build)
{
    UBYTE chunk[2048];
    BOOL finished = FALSE, failed = FALSE, aborted = FALSE;
    ULONG n;
    char text[160];

    if (build->run == NULL)
        return;

    set(build->list, MUIA_NList_Quiet, TRUE);
    do
    {
        n = AvibeRunnerRead(build->run, chunk, sizeof(chunk), &finished,
                            &failed, &aborted);
        if (n > 0)
            FeedBytes(build, chunk, n);
    } while (n > 0);
    set(build->list, MUIA_NList_Quiet, FALSE);
    if (build->rows > 0)
        DoMethod(build->list, MUIM_NList_Jump, MUIV_NList_Jump_Bottom);

    if (!finished)
    {
        snprintf(text, sizeof(text), "%s ...  %lu Fehler, %lu Warnungen",
                 build->label, (unsigned long)build->errors,
                 (unsigned long)build->warnings);
        SetSummary(build, text);
        return;
    }

    FinishLine(build);
    if (build->truncated)
        AddLine(build, "... Ausgabe gekuerzt");

    if (failed)
        SetSummary(build, "Befehl konnte nicht gestartet werden "
                          "(PIPE: verfuegbar? Make-Befehl gesetzt?)");
    else if (aborted)
        SetSummary(build, "Abgebrochen");
    else if (build->errors > 0)
    {
        snprintf(text, sizeof(text), "%s: FEHLER  %lu Fehler, %lu Warnungen",
                 build->label, (unsigned long)build->errors,
                 (unsigned long)build->warnings);
        SetSummary(build, text);
    }
    else
    {
        snprintf(text, sizeof(text), "%s: fertig  %lu Warnungen",
                 build->label, (unsigned long)build->warnings);
        SetSummary(build, text);
    }

    AvibeRunnerFree(build->run);
    build->run = NULL;
    set(build->stopButton, MUIA_Disabled, TRUE);
}

BOOL AvibeBuildStart(struct AvibeBuild *build, CONST_STRPTR dir,
                     CONST_STRPTR command, CONST_STRPTR label,
                     CONST_STRPTR paths)
{
    if (!build->ready || build->run != NULL || command == NULL ||
        command[0] == '\0')
        return FALSE;

    ClearRows(build);
    build->errors = 0;
    build->warnings = 0;
    build->partialLength = 0;
    build->escState = 0;
    snprintf(build->dir, sizeof(build->dir), "%s", dir != NULL ? dir : "");
    snprintf(build->label, sizeof(build->label), "%s", label);

    /* Befehlszeile als erste Zeile der Ausgabe. */
    AddLine(build, command);
    build->errors = 0;
    build->warnings = 0;

    build->run = AvibeRunnerStart(command, build->dir, build->mainTask,
                                  AvibeBuildSignalMask(build), "build", paths);
    if (build->run == NULL)
    {
        SetSummary(build, "Der Befehl konnte nicht gestartet werden.");
        return FALSE;
    }
    SetSummary(build, "Starte ...");
    set(build->stopButton, MUIA_Disabled, FALSE);
    return TRUE;
}

void AvibeBuildAbort(struct AvibeBuild *build)
{
    if (build->run != NULL)
        AvibeRunnerAbort(build->run);
}

/* Doppelklick: Datei oeffnen und an die Stelle springen. */
static void Jump(struct AvibeBuild *build, struct AvibeWorkspace *ws)
{
    ULONG active = 0;
    LONG index;
    const struct AvibeBuildLocation *loc;
    char path[AVIBE_BUILD_DIRLEN + AVIBE_BUILD_FILELEN];
    struct AvibeDocument *doc;

    GetAttr(MUIA_NList_Active, build->list, &active);
    if ((LONG)active < 0 || active >= build->rows)
        return;
    index = build->rowLocation[active];
    if (index < 0)
        return;
    loc = &build->locations[index];

    if (!AvibeBuildResolvePath(path, sizeof(path), build->dir, loc->file))
        return;
    if (!AvibeWorkspaceOpenPath(ws, path, FALSE))
    {
        AvibeUiShowMessage(build->app, NULL, "Build",
                           "Die Datei kann nicht geoeffnet werden.");
        return;
    }

    doc = AvibeWorkspaceActiveDocument(ws);
    if (doc == NULL)
        return;
    AvibeWorkspaceActivateDocument(ws, doc);
    set(doc->editor, MUIA_TextEditor_CursorY, (ULONG)(loc->line - 1));
    set(doc->editor, MUIA_TextEditor_CursorX,
        (ULONG)(loc->column > 0 ? loc->column - 1 : 0));
}

BOOL AvibeBuildHandle(struct AvibeBuild *build, struct AvibeWorkspace *ws,
                      LONG returnID)
{
    switch (returnID)
    {
        case AVIBE_ID_BUILD_STOP:
            AvibeBuildAbort(build);
            return TRUE;
        case AVIBE_ID_BUILD_CLEAR:
            if (build->run == NULL)
            {
                ClearRows(build);
                SetSummary(build, "Bereit");
            }
            return TRUE;
        case AVIBE_ID_BUILD_JUMP:
            Jump(build, ws);
            return TRUE;
    }
    return FALSE;
}

void AvibeBuildFree(struct AvibeBuild *build)
{
    if (build->run != NULL)
    {
        AvibeRunnerFree(build->run);
        build->run = NULL;
    }
    if (build->lines != NULL)
    {
        ULONG i;

        for (i = 0; i < build->rows; i++)
            if (build->lines[i] != NULL)
                FreeVec(build->lines[i]);
        FreeVec(build->lines);
        build->lines = NULL;
    }
    if (build->rowLocation != NULL)
    {
        FreeVec(build->rowLocation);
        build->rowLocation = NULL;
    }
    if (build->locations != NULL)
    {
        FreeVec(build->locations);
        build->locations = NULL;
    }
    if (build->ready && build->sigBit >= 0)
        FreeSignal(build->sigBit);
    build->sigBit = -1;
    build->ready = FALSE;
}
