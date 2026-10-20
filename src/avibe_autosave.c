#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <exec/memory.h>
#include <exec/exectags.h>
#include <devices/timer.h>
#include <libraries/mui.h>

#include <proto/exec.h>
#include <proto/muimaster.h>

#include <stdio.h>
#include <string.h>

#include "avibe_autosave.h"
#include "avibe_document.h"
#include "avibe_editor.h"
#include "avibe_file.h"
#include "avibe_log.h"
#include "avibe_workspace.h"

/* ------------------------------------------------------------------------ */
/* Takt                                                                     */
/* ------------------------------------------------------------------------ */

BOOL AvibeAutosaveInit(struct AvibeAutosave *as)
{
    memset(as, 0, sizeof(*as));

    as->port = (struct MsgPort *)AllocSysObjectTags(ASOT_PORT, TAG_DONE);
    if (as->port == NULL)
        return FALSE;

    as->request = (struct TimeRequest *)AllocSysObjectTags(ASOT_IOREQUEST,
        ASOIOR_Size, sizeof(struct TimeRequest),
        ASOIOR_ReplyPort, as->port,
        TAG_DONE);
    if (as->request == NULL)
    {
        FreeSysObject(ASOT_PORT, as->port);
        as->port = NULL;
        return FALSE;
    }

    if (OpenDevice("timer.device", UNIT_VBLANK,
                   (struct IORequest *)as->request, 0) != 0)
    {
        FreeSysObject(ASOT_IOREQUEST, as->request);
        FreeSysObject(ASOT_PORT, as->port);
        as->request = NULL;
        as->port = NULL;
        return FALSE;
    }

    as->deviceOpen = TRUE;
    return TRUE;
}

static void AvibeAutosaveStart(struct AvibeAutosave *as)
{
    if (!as->deviceOpen || as->minutes == 0 || as->pending)
        return;

    as->request->Request.io_Command = TR_ADDREQUEST;
    as->request->Time.Seconds = as->minutes * 60;
    as->request->Time.Microseconds = 0;
    SendIO((struct IORequest *)as->request);
    as->pending = TRUE;
}

/* Laufende Zeitanforderung abbrechen und die Antwort abholen. */
static void AvibeAutosaveStop(struct AvibeAutosave *as)
{
    if (!as->deviceOpen || !as->pending)
        return;

    AbortIO((struct IORequest *)as->request);
    WaitIO((struct IORequest *)as->request);
    as->pending = FALSE;
}

void AvibeAutosaveSetInterval(struct AvibeAutosave *as, ULONG minutes)
{
    if (as == NULL || !as->deviceOpen)
        return;
    if (minutes > 60)
        minutes = 60;
    if (minutes == as->minutes && (as->pending || minutes == 0))
        return;

    AvibeAutosaveStop(as);
    as->minutes = minutes;
    AvibeAutosaveStart(as);
}

ULONG AvibeAutosaveSignalMask(const struct AvibeAutosave *as)
{
    if (as == NULL || as->port == NULL || !as->pending)
        return 0;
    return 1UL << as->port->mp_SigBit;
}

void AvibeAutosaveFree(struct AvibeAutosave *as)
{
    if (as == NULL)
        return;

    AvibeAutosaveStop(as);
    if (as->deviceOpen)
    {
        CloseDevice((struct IORequest *)as->request);
        as->deviceOpen = FALSE;
    }
    if (as->request != NULL)
        FreeSysObject(ASOT_IOREQUEST, as->request);
    if (as->port != NULL)
        FreeSysObject(ASOT_PORT, as->port);
    as->request = NULL;
    as->port = NULL;
}

/* ------------------------------------------------------------------------ */
/* Sicherungen                                                              */
/* ------------------------------------------------------------------------ */

static void AvibeAutosaveFileName(char *out, ULONG size, LONG slot)
{
    snprintf(out, size, "%s/doc%ld.txt", AVIBE_RECOVER_DIR, (long)slot);
}

void AvibeAutosaveClear(void)
{
    char name[96];
    LONG slot;

    if (!AvibeFileExists(AVIBE_RECOVER_DIR))
        return;

    for (slot = 0; slot < AVIBE_MAX_DOCUMENTS; slot++)
    {
        AvibeAutosaveFileName(name, sizeof(name), slot);
        AvibeFileDelete(name);
    }
    AvibeFileDelete(AVIBE_RECOVER_INDEX);
    AvibeFileDelete(AVIBE_RECOVER_DIR);
}

/* Alle geaenderten Dokumente ablegen; ohne Aenderungen bleibt nichts uebrig. */
static void AvibeAutosaveWrite(struct AvibeWorkspace *ws)
{
    char name[96];
    char *index;
    ULONG indexSize = 64;
    ULONG used = 0;
    ULONG i;
    ULONG written = 0;

    for (i = 0; i < ws->count; i++)
    {
        if (ws->docs[i]->path != NULL)
            indexSize += (ULONG)strlen(ws->docs[i]->path);
        indexSize += 16;
    }
    index = (char *)AllocVecTags(indexSize, AVT_Type, MEMF_PRIVATE,
                                 AVT_ClearWithValue, 0, TAG_DONE);
    if (index == NULL)
        return;

    if (!AvibeFileMakeDir(AVIBE_RECOVER_DIR))
    {
        FreeVec(index);
        return;
    }

    for (i = 0; i < ws->count; i++)
    {
        struct AvibeDocument *doc = ws->docs[i];
        STRPTR text;
        LONG dosError = 0;
        BOOL ok;

        AvibeAutosaveFileName(name, sizeof(name), doc->slot);
        if (!AvibeEditorIsChanged(doc->editor))
        {
            /* Nicht (mehr) geaendert: eine alte Sicherung entfernen. */
            AvibeFileDelete(name);
            continue;
        }

        text = AvibeEditorExportText(doc->editor);
        if (text == NULL)
            continue;
        ok = AvibeFileWrite(name, text, &dosError);
        FreeVec(text);
        if (!ok)
        {
            AvibeLogEvent("AUTOSAVE: Schreiben fehlgeschlagen, DOS-Fehler",
                          (ULONG)dosError);
            continue;
        }

        used += (ULONG)snprintf(index + used, indexSize - used, "%ld\t%s\n",
                                (long)doc->slot,
                                doc->path != NULL ? doc->path : "");
        written++;
    }

    if (written > 0)
    {
        LONG dosError = 0;

        if (!AvibeFileWrite(AVIBE_RECOVER_INDEX, index, &dosError))
            AvibeLogEvent("AUTOSAVE: Index nicht geschrieben, DOS-Fehler",
                          (ULONG)dosError);
    }
    else
        AvibeAutosaveClear();

    FreeVec(index);
}

void AvibeAutosavePoll(struct AvibeAutosave *as, struct AvibeWorkspace *ws)
{
    if (as == NULL || as->port == NULL || !as->pending)
        return;
    if (GetMsg(as->port) == NULL)
        return;

    /* Zeit abgelaufen: Anforderung ist beantwortet. */
    as->pending = FALSE;
    AvibeAutosaveWrite(ws);
    AvibeAutosaveStart(as);
}

/* ------------------------------------------------------------------------ */
/* Wiederherstellen                                                         */
/* ------------------------------------------------------------------------ */

BOOL AvibeAutosaveRecover(struct AvibeWorkspace *ws)
{
    STRPTR index = NULL;
    ULONG length = 0;
    LONG dosError = 0;
    STRPTR p;
    STRPTR end;
    ULONG count = 0;
    LONG choice;
    BOOL restored = FALSE;

    if (!AvibeFileRead(AVIBE_RECOVER_INDEX, &index, &length, &dosError))
        return FALSE;

    for (p = index; p < index + length; p++)
        if (*p == '\n')
            count++;
    if (count == 0)
    {
        AvibeFileFree(index);
        AvibeAutosaveClear();
        return FALSE;
    }

    choice = MUI_Request(ws->app, ws->window, 0, "Wiederherstellung",
                         "_Wiederherstellen|*_Verwerfen",
                         "Avibe Coder wurde nicht ordnungsgemaess beendet.\n"
                         "Es gibt %ld gesicherte Dokumente mit\n"
                         "ungespeicherten Aenderungen.\n"
                         "Sollen sie wiederhergestellt werden?",
                         (long)count);
    if (choice != 1)
    {
        AvibeFileFree(index);
        AvibeAutosaveClear();
        return FALSE;
    }

    p = index;
    end = index + length;
    while (p < end)
    {
        STRPTR line = p;
        STRPTR tab;
        LONG slot = 0;
        STRPTR text = NULL;
        ULONG textLength = 0;
        char name[96];

        while (p < end && *p != '\n')
            p++;
        if (p < end)
            *p++ = '\0';
        else
            *p = '\0';
        if (line[0] == '\0')
            continue;

        tab = strchr(line, '\t');
        if (tab == NULL)
            continue;
        *tab++ = '\0';
        while (*line >= '0' && *line <= '9')
            slot = slot * 10 + (LONG)(*line++ - '0');

        AvibeAutosaveFileName(name, sizeof(name), slot);
        if (!AvibeFileRead(name, &text, &textLength, &dosError))
            continue;

        if (AvibeWorkspaceAddRecovered(ws, tab[0] != '\0' ? tab : NULL, text))
            restored = TRUE;
        AvibeFileFree(text);
    }

    AvibeFileFree(index);
    return restored;
}
