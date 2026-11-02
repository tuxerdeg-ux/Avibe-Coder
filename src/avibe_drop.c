/*
 * Drag & Drop (siehe avibe_drop.h). MUI meldet eine Ablage ueber das Attribut
 * MUIA_AppMessage des Fensters (MUIA_Window_AppWindow muss gesetzt sein).
 */

#define __USE_INLINE__

#include <exec/types.h>
#include <dos/dos.h>
#include <dos/exall.h>
#include <dos/dosextens.h>
#include <workbench/workbench.h>
#include <workbench/startup.h>
#include <libraries/mui.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <SDI_hook.h>

#include <stdio.h>
#include <string.h>

#include "avibe_drop.h"

static char queue[AVIBE_DROP_MAX][AVIBE_DROP_PATHLEN];
static ULONG queueHead = 0;
static ULONG queueCount = 0;

static void Push(const char *path)
{
    if (queueCount >= AVIBE_DROP_MAX)
        return;
    strncpy(queue[(queueHead + queueCount) % AVIBE_DROP_MAX], path,
            AVIBE_DROP_PATHLEN - 1);
    queue[(queueHead + queueCount) % AVIBE_DROP_MAX][AVIBE_DROP_PATHLEN - 1] = '\0';
    queueCount++;
}

/* MUIM_CallHook: params[0] ist der Wert von MUIA_AppMessage (struct AppMessage *). */
HOOKPROTO(AvibeDropHook, void, Object *obj, IPTR *params)
{
    struct AppMessage *am = (struct AppMessage *)params[0];
    LONG i;

    if (am == NULL || am->am_Type != AMTYPE_APPWINDOW)
        return;

    for (i = 0; i < am->am_NumArgs; i++)
    {
        struct WBArg *arg = &am->am_ArgList[i];
        char path[AVIBE_DROP_PATHLEN];

        if (arg->wa_Lock == 0)
            continue;
        if (!NameFromLock(arg->wa_Lock, path, sizeof(path)))
            continue;
        if (arg->wa_Name != NULL && arg->wa_Name[0] != '\0')
        {
            if (!AddPart(path, arg->wa_Name, sizeof(path)))
                continue;
        }
        Push(path);
    }

    if (queueCount > 0)
        DoMethod(_app(obj), MUIM_Application_ReturnID, AVIBE_ID_DROP);
}
MakeHook(AvibeDropHookStatic, AvibeDropHook);

void AvibeDropAttach(Object *window)
{
    if (window == NULL)
        return;
    DoMethod(window, MUIM_Notify, MUIA_AppMessage, MUIV_EveryTime,
             MUIV_Notify_Self, 3, MUIM_CallHook, &AvibeDropHookStatic,
             MUIV_TriggerValue);
}

BOOL AvibeDropNext(char *path, ULONG size, BOOL *isDir)
{
    struct ExamineData *dat;

    if (queueCount == 0)
        return FALSE;

    snprintf(path, size, "%s", queue[queueHead]);
    queueHead = (queueHead + 1) % AVIBE_DROP_MAX;
    queueCount--;

    *isDir = FALSE;
    dat = ExamineObjectTags(EX_StringNameInput, path, TAG_DONE);
    if (dat != NULL)
    {
        *isDir = EXD_IS_DIRECTORY(dat) ? TRUE : FALSE;
        FreeDosObject(DOS_EXAMINEDATA, dat);
    }
    return TRUE;
}
