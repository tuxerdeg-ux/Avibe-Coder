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
#include <mui/AvibeEditor_mcc.h>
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
#include "avibe_projectfile.h"
#include "avibe_version.h"
#include "avibe_runner.h"
#include "avibe_ui_state.h"
#include "avibe_nav.h"
#include "avibe_workspace.h"
#include "avibe_locale.h"
#include "avibe_msg.h"

/* NList-Steuerzeichen vor Fehler- und Warnzeilen (ESC P[RRGGBB] = Farbe,
   ESC b = fett). Leer lassen = alle Zeilen gleich. */
#define AVIBE_BUILD_STYLE_ERROR   "\33P[900000]\33b"
#define AVIBE_BUILD_STYLE_WARNING "\33P[8A4B00]"
#define AVIBE_BUILD_STYLE_NOTE    "\33P[1C4A9E]"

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
    build->diagLines = (char **)AllocVecTags(
        AVIBE_BUILD_MAXLOCS * sizeof(char *), AVT_Type, MEMF_PRIVATE,
        AVT_ClearWithValue, 0, TAG_DONE);
    build->diagLocations = (struct AvibeBuildLocation *)AllocVecTags(
        AVIBE_BUILD_MAXLOCS * sizeof(struct AvibeBuildLocation),
        AVT_Type, MEMF_PRIVATE, AVT_ClearWithValue, 0, TAG_DONE);
    if (build->lines == NULL || build->rowLocation == NULL ||
        build->locations == NULL || build->diagLines == NULL ||
        build->diagLocations == NULL)
    {
        build->ready = TRUE;        /* AvibeBuildFree gibt alles frei */
        AvibeBuildFree(build);
        return FALSE;
    }

    snprintf(build->diagText, sizeof(build->diagText),
             MSG(MSG_NO_MESSAGES_YET));
    build->ready = TRUE;
    return TRUE;
}

Object *AvibeBuildCreateLayout(struct AvibeBuild *build)
{
    Object *list, *view, *run, *start, *clean, *stop, *clear, *layout;

    view = NListviewObject,
        MUIA_NListview_NList, list = NListObject,
            MUIA_NList_Format, "",
            MUIA_NList_Title, FALSE,
        End,
        MUIA_Weight, 100,
    End;

    layout = VGroup,
        Child, HGroup,
            Child, run = SimpleButton(MSG(MSG_BUILD)),
            Child, start = SimpleButton(MSG(MSG_RUN)),
            Child, clean = SimpleButton(MSG(MSG_CLEAN)),
            Child, stop = SimpleButton(MSG(MSG_STOP)),
            Child, clear = SimpleButton(MSG(MSG_CLEAR)),
            Child, HSpace(0),
        End,
        Child, view,
    End;

    if (layout == NULL || list == NULL || view == NULL ||
        run == NULL || start == NULL || clean == NULL || stop == NULL || clear == NULL)
    {
        if (layout != NULL)
            MUI_DisposeObject(layout);
        return NULL;
    }

    build->list = list;
    build->runButton = run;
    build->startButton = start;
    build->cleanButton = clean;
    build->stopButton = stop;
    build->clearButton = clear;
    return layout;
}

Object *AvibeBuildCreateDiagLayout(struct AvibeBuild *build)
{
    Object *summary, *list, *view, *layout;

    summary = TextObject,
        MUIA_Text_Contents, build->diagText,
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
        Child, summary,
        Child, view,
    End;

    if (layout == NULL || summary == NULL || list == NULL || view == NULL)
    {
        if (layout != NULL)
            MUI_DisposeObject(layout);
        return NULL;
    }

    build->diagSummary = summary;
    build->diagList = list;
    return layout;
}

void AvibeBuildAttach(struct AvibeBuild *build, Object *app)
{
    build->app = app;
    if (build->list == NULL)
        return;

    DoMethod(build->runButton, MUIM_Notify, MUIA_Pressed, FALSE, app, 2,
             MUIM_Application_ReturnID, AVIBE_ID_BUILD_RUN);
    DoMethod(build->startButton, MUIM_Notify, MUIA_Pressed, FALSE, app, 2,
             MUIM_Application_ReturnID, AVIBE_ID_BUILD_START);
    DoMethod(build->cleanButton, MUIM_Notify, MUIA_Pressed, FALSE, app, 2,
             MUIM_Application_ReturnID, AVIBE_ID_BUILD_CLEAN);
    DoMethod(build->stopButton, MUIM_Notify, MUIA_Pressed, FALSE, app, 2,
             MUIM_Application_ReturnID, AVIBE_ID_BUILD_STOP);
    DoMethod(build->clearButton, MUIM_Notify, MUIA_Pressed, FALSE, app, 2,
             MUIM_Application_ReturnID, AVIBE_ID_BUILD_CLEAR);
    DoMethod(build->list, MUIM_Notify, MUIA_NList_DoubleClick,
             MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
             AVIBE_ID_BUILD_JUMP);
    if (build->diagList != NULL)
        DoMethod(build->diagList, MUIM_Notify, MUIA_NList_DoubleClick,
                 MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                 AVIBE_ID_BUILD_DIAGJUMP);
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

/* Zusammenfassung: steht ueber der Liste im Reiter Debugging Infos. */
static void SetSummary(struct AvibeBuild *build, const char *text)
{
    snprintf(build->diagText, sizeof(build->diagText), "%s", text);
    if (build->diagSummary != NULL)
        set(build->diagSummary, MUIA_Text_Contents, build->diagText);
}

/*
 * build.log im Projektordner: komplette Ausgabe des letzten Builds (nicht nur
 * die angezeigten Zeilen), mit Befehl, Ordner und Ergebnis. Zum Anhaengen an
 * Fehlerberichte. Programmlaeufe ("Starten") werden nicht protokolliert.
 */
static void OpenBuildLog(struct AvibeBuild *build, CONST_STRPTR command)
{
    char path[AVIBE_BUILD_DIRLEN + 32];
    FILE *file;

    build->log = NULL;
    if (build->program || build->dir[0] == '\0' ||
        !AvibeProjectJoinPath(path, sizeof(path), build->dir,
                              AVIBE_BUILD_LOGFILE))
        return;
    file = fopen(path, "w");
    if (file == NULL)
        return;
    fprintf(file, MSG(MSG_AVIBE_CODER_S_S_FOLDER),
            AVIBE_VERSION_STRING, build->label, build->dir, command);
    fflush(file);
    build->log = file;
}

static void WriteBuildLog(struct AvibeBuild *build, const UBYTE *data,
                          ULONG count)
{
    if (build->log != NULL && count > 0)
    {
        fwrite(data, 1, count, (FILE *)build->log);
        fflush((FILE *)build->log);
    }
}

static void CloseBuildLog(struct AvibeBuild *build, const char *result)
{
    if (build->log == NULL)
        return;
    if (result != NULL)
        fprintf((FILE *)build->log,
                "\n----------------------------------------\n%s\n", result);
    fclose((FILE *)build->log);
    build->log = NULL;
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

static void ClearDiag(struct AvibeBuild *build)
{
    ULONG i;

    if (build->diagList != NULL)
        DoMethod(build->diagList, MUIM_NList_Clear);
    for (i = 0; i < build->diagRows; i++)
    {
        if (build->diagLines[i] != NULL)
            FreeVec(build->diagLines[i]);
        build->diagLines[i] = NULL;
    }
    build->diagRows = 0;
    snprintf(build->diagText, sizeof(build->diagText), "%s", MSG(MSG_NO_MESSAGES_YET));
    if (build->diagSummary != NULL)
        set(build->diagSummary, MUIA_Text_Contents, build->diagText);
}

/* Fehler oder Warnung in die Liste der Debugging Infos aufnehmen. */
static void AddDiag(struct AvibeBuild *build, ULONG kind,
                    const struct AvibeBuildMessage *message)
{
    char text[AVIBE_BUILD_LINELEN + AVIBE_BUILD_FILELEN];
    const char *style = kind == AVIBE_BUILD_ERROR ? AVIBE_BUILD_STYLE_ERROR
                                                  : AVIBE_BUILD_STYLE_WARNING;
    const char *word = kind == AVIBE_BUILD_ERROR ? MSG(MSG_ERROR) : MSG(MSG_WARNING);
    struct AvibeBuildLocation *loc;
    char *copy;
    size_t length;

    if (build->diagRows >= AVIBE_BUILD_MAXLOCS)
        return;

    if (message->hasLocation)
    {
        if (message->column > 0)
            snprintf(text, sizeof(text), MSG(MSG_S_S_S_LINE_LU),
                     style, word, message->file,
                     (unsigned long)message->line,
                     (unsigned long)message->column, message->message);
        else
            snprintf(text, sizeof(text), MSG(MSG_S_S_S_LINE_LU_2), style,
                     word, message->file, (unsigned long)message->line,
                     message->message);
    }
    else
        snprintf(text, sizeof(text), "%s%s  %s", style, word,
                 message->message);

    length = strlen(text) + 1;
    copy = (char *)AllocVecTags((ULONG)length, AVT_Type, MEMF_PRIVATE,
                                TAG_DONE);
    if (copy == NULL)
        return;
    memcpy(copy, text, length);

    build->diagLines[build->diagRows] = copy;
    loc = &build->diagLocations[build->diagRows];
    if (message->hasLocation)
    {
        snprintf(loc->file, sizeof(loc->file), "%s", message->file);
        loc->line = message->line;
        loc->column = message->column;
    }
    else
    {
        loc->file[0] = '\0';
        loc->line = 0;
        loc->column = 0;
    }
    build->diagRows++;
}

/*
 * Gesammelte Meldungen in die Liste einfuegen. Das geschieht erst, wenn der
 * Reiter Debugging Infos sichtbar ist: NList berechnet die Spaltenbreite beim
 * Einfuegen, in einem verdeckten Reiter ergibt das Breite 0 (Text erst nach
 * einem Klick sichtbar).
 */
static void FillDiagList(struct AvibeBuild *build)
{
    ULONG i;

    DoMethod(build->diagList, MUIM_NList_Clear);

    /*
     * Das Umschalten des Reiters wird von MUI erst in der Hauptschleife
     * gelayoutet. Darum die Zeilen per PushMethod einfuegen: sie laufen erst
     * nach dem Layout, wenn die Liste wirklich sichtbar ist.
     */
    for (i = 0; i < build->diagRows; i++)
        DoMethod(build->app, MUIM_Application_PushMethod, build->diagList, 3,
                 MUIM_NList_InsertSingle, build->diagLines[i],
                 MUIV_NList_Insert_Bottom);
    if (build->diagRows > 0)
    {
        DoMethod(build->app, MUIM_Application_PushMethod, build->diagList, 2,
                 MUIM_NList_Jump, MUIV_NList_Jump_Top);
        DoMethod(build->app, MUIM_Application_PushMethod, build->diagList, 2,
                 MUIM_NList_Redraw, MUIV_NList_Redraw_All);
    }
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
        AddDiag(build, kind, &message);
    }
    else if (kind == AVIBE_BUILD_WARNING)
    {
        build->warnings++;
        style = AVIBE_BUILD_STYLE_WARNING;
        AddDiag(build, kind, &message);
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
        {
            WriteBuildLog(build, chunk, n);
            FeedBytes(build, chunk, n);
        }
    } while (n > 0);
    set(build->list, MUIA_NList_Quiet, FALSE);
    if (build->rows > 0)
        DoMethod(build->list, MUIM_NList_Jump, MUIV_NList_Jump_Bottom);

    if (!finished)
    {
        snprintf(text, sizeof(text), MSG(MSG_S_LU_ERRORS_LU_WARNINGS), build->label, (unsigned long)build->errors,
                 (unsigned long)build->warnings, (unsigned long)build->rows);
        SetSummary(build, text);
        return;
    }

    FinishLine(build);
    if (build->truncated)
        AddLine(build, MSG(MSG_OUTPUT_TRUNCATED));

    if (failed)
        SetSummary(build, MSG(MSG_THE_COMMAND_COULD_NOT_BE));
    else if (aborted)
        SetSummary(build, MSG(MSG_ABORTED));
    else if (build->program)
    {
        snprintf(text, sizeof(text), MSG(MSG_S_FINISHED_LU_LINES_OF),
                 build->label, (unsigned long)build->rows);
        SetSummary(build, text);
    }
    else
    {
        snprintf(text, sizeof(text),
                 MSG(MSG_S_S_LU_ERRORS_LU),
                 build->label, build->errors > 0 ? MSG(MSG_ERROR_2) : "fertig",
                 (unsigned long)build->errors,
                 (unsigned long)build->warnings, (unsigned long)build->rows,
                 build->diagRows > 0 ? MSG(MSG_DOUBLE_CLICK_JUMPS_TO_THE) : "");
        SetSummary(build, text);
    }

    CloseBuildLog(build, build->diagText);
    AvibeRunnerFree(build->run);
    build->run = NULL;
    set(build->stopButton, MUIA_Disabled, TRUE);

    /* Fehler und Warnungen: Liste der Debugging Infos zeigen. */
    if (!failed && !aborted && !build->program && build->diagRows > 0 &&
        build->pages != NULL)
        set(build->pages, MUIA_Group_ActivePage, AVIBE_BUILD_DIAG_PAGE);

    /* Erst jetzt, bei sichtbarem Reiter, die Meldungen in die Liste einfuegen. */
    if (build->diagRows > 0)
        FillDiagList(build);
    DoMethod(build->list, MUIM_NList_Redraw, MUIV_NList_Redraw_All);
}

static BOOL StartRun(struct AvibeBuild *build, CONST_STRPTR dir,
                     CONST_STRPTR command, CONST_STRPTR label,
                     CONST_STRPTR paths, BOOL program)
{
    if (!build->ready || build->run != NULL || command == NULL ||
        command[0] == '\0')
        return FALSE;

    ClearRows(build);
    ClearDiag(build);
    build->errors = 0;
    build->warnings = 0;
    build->partialLength = 0;
    build->escState = 0;
    snprintf(build->dir, sizeof(build->dir), "%s", dir != NULL ? dir : "");
    snprintf(build->label, sizeof(build->label), "%s", label);
    build->program = program;

    OpenBuildLog(build, command);

    /* Befehlszeile als erste Zeile der Ausgabe. */
    AddLine(build, command);
    build->errors = 0;
    build->warnings = 0;

    build->run = AvibeRunnerStart(command, build->dir, build->mainTask,
                                  AvibeBuildSignalMask(build), "build", paths);
    if (build->run == NULL)
    {
        SetSummary(build, MSG(MSG_THE_COMMAND_COULD_NOT_BE_2));
        CloseBuildLog(build, MSG(MSG_THE_COMMAND_COULD_NOT_BE_2));
        return FALSE;
    }
    SetSummary(build, MSG(MSG_STARTING));
    set(build->stopButton, MUIA_Disabled, FALSE);
    return TRUE;
}

BOOL AvibeBuildStart(struct AvibeBuild *build, CONST_STRPTR dir,
                     CONST_STRPTR command, CONST_STRPTR label,
                     CONST_STRPTR paths)
{
    return StartRun(build, dir, command, label, paths, FALSE);
}

BOOL AvibeBuildStartProgram(struct AvibeBuild *build, CONST_STRPTR dir,
                            CONST_STRPTR command, CONST_STRPTR paths)
{
    return StartRun(build, dir, command, MSG(MSG_RUN), paths, TRUE);
}

void AvibeBuildShowText(struct AvibeBuild *build, CONST_STRPTR dir,
                        CONST_STRPTR label, CONST_STRPTR text)
{
    const char *p = text;
    char line[AVIBE_BUILD_LINELEN];
    char summary[AVIBE_BUILD_LINELEN + 64];
    ULONG locations;

    if (!build->ready || build->run != NULL || text == NULL)
        return;

    ClearRows(build);
    ClearDiag(build);
    build->errors = 0;
    build->warnings = 0;
    build->partialLength = 0;
    build->escState = 0;
    snprintf(build->dir, sizeof(build->dir), "%s", dir != NULL ? dir : "");
    snprintf(build->label, sizeof(build->label), "%s", label);
    build->program = TRUE;

    while (*p != '\0' && build->rows < AVIBE_BUILD_MAXROWS)
    {
        const char *eol = strchr(p, '\n');
        size_t n = eol != NULL ? (size_t)(eol - p) : strlen(p);
        size_t k;

        if (n >= sizeof(line))
            n = sizeof(line) - 1;
        for (k = 0; k < n; k++)
            line[k] = (p[k] == '\t' || (unsigned char)p[k] >= 32) ? p[k] : ' ';
        while (n > 0 && line[n - 1] == ' ')
            n--;
        line[n] = '\0';
        AddLine(build, line);
        if (eol == NULL)
            break;
        p = eol + 1;
    }
    build->errors = 0;
    build->warnings = 0;

    locations = build->locationCount;
    snprintf(summary, sizeof(summary), MSG(MSG_CRASH_LOG_SUMMARY), label,
             (long)locations);
    SetSummary(build, summary);
}

void AvibeBuildAbort(struct AvibeBuild *build)
{
    if (build->run != NULL)
        AvibeRunnerAbort(build->run);
}

/* Datei oeffnen und an die Stelle springen. */
static void JumpTo(struct AvibeBuild *build, struct AvibeWorkspace *ws,
                   const struct AvibeBuildLocation *loc)
{
    char path[AVIBE_BUILD_DIRLEN + AVIBE_BUILD_FILELEN];
    struct AvibeDocument *doc;

    if (loc->line == 0 || loc->file[0] == '\0')
        return;
    if (!AvibeBuildResolvePath(path, sizeof(path), build->dir, loc->file))
        return;
    AvibeNavRemember(ws);           /* Stelle vor dem Sprung fuer "Zurueck" merken */
    if (!AvibeWorkspaceOpenPath(ws, path, FALSE))
    {
        AvibeUiShowMessage(build->app, NULL, MSG(MSG_BUILD_2),
                           MSG(MSG_THE_FILE_CANNOT_BE_OPENED));
        return;
    }

    doc = AvibeWorkspaceActiveDocument(ws);
    if (doc == NULL)
        return;
    AvibeWorkspaceActivateDocument(ws, doc);
    set(doc->editor, MUIA_AvibeEditor_CursorY, (ULONG)(loc->line - 1));
    set(doc->editor, MUIA_AvibeEditor_CursorX,
        (ULONG)(loc->column > 0 ? loc->column - 1 : 0));
}

/* Doppelklick im Reiter Build. */
static void Jump(struct AvibeBuild *build, struct AvibeWorkspace *ws)
{
    ULONG active = 0;
    LONG index;

    GetAttr(MUIA_NList_Active, build->list, &active);
    if ((LONG)active < 0 || active >= build->rows)
        return;
    index = build->rowLocation[active];
    if (index >= 0)
        JumpTo(build, ws, &build->locations[index]);
}

/* Doppelklick im Reiter Debugging Infos. */
static void JumpDiag(struct AvibeBuild *build, struct AvibeWorkspace *ws)
{
    ULONG active = 0;

    GetAttr(MUIA_NList_Active, build->diagList, &active);
    if ((LONG)active < 0 || active >= build->diagRows)
        return;
    JumpTo(build, ws, &build->diagLocations[active]);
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
                ClearDiag(build);
                SetSummary(build, MSG(MSG_READY));
            }
            return TRUE;
        case AVIBE_ID_BUILD_JUMP:
            Jump(build, ws);
            return TRUE;
        case AVIBE_ID_BUILD_DIAGJUMP:
            JumpDiag(build, ws);
            return TRUE;
    }
    return FALSE;
}

void AvibeBuildFree(struct AvibeBuild *build)
{
    CloseBuildLog(build, MSG(MSG_ABORTED_AVIBE_WAS_CLOSED));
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
    if (build->diagLines != NULL)
    {
        ULONG i;

        for (i = 0; i < build->diagRows; i++)
            if (build->diagLines[i] != NULL)
                FreeVec(build->diagLines[i]);
        FreeVec(build->diagLines);
        build->diagLines = NULL;
    }
    if (build->diagLocations != NULL)
    {
        FreeVec(build->diagLocations);
        build->diagLocations = NULL;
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
