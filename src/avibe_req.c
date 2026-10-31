#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exectags.h>
#include <intuition/intuition.h>
#include <libraries/asl.h>
#include <libraries/mui.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <string.h>

#include "avibe_req.h"
#include "avibe_log.h"
#include "avibe_locale.h"
#include "avibe_msg.h"

static void AvibeRequestShowError(Object *app, Object *parentWindow,
                                  CONST_STRPTR message)
{
    MUI_Request(app, parentWindow, 0, MSG(MSG_FILE_SELECTION), MSG(MSG_OK), "%s", message);
}

BOOL AvibeRequestFile(Object *app, Object *parentWindow, BOOL save,
                      CONST_STRPTR initialPath, STRPTR *selectedPath)
{
    struct FileRequester *fileRequester;
    struct Window *rawWindow = NULL;
    APTR requester;
    STRPTR initialFile = "";
    STRPTR initialDrawer = NULL;
    STRPTR path = NULL;
    ULONG drawerLength = 0;
    ULONG fileLength;
    ULONG pathLength;
    BOOL accepted;

    if (selectedPath == NULL)
        return FALSE;
    *selectedPath = NULL;

    if (app == NULL || parentWindow == NULL)
        return FALSE;

    if (!GetAttr(MUIA_Window_Window, parentWindow,
                 (ULONG *)(void *)&rawWindow) || rawWindow == NULL)
    {
        AvibeRequestShowError(app, parentWindow,
                              MSG(MSG_THE_APPLICATION_WINDOW_IS_NOT));
        return FALSE;
    }

    if (initialPath != NULL)
    {
        ULONG length = (ULONG)strlen(initialPath);
        ULONG index = length;

        while (index != 0)
        {
            char separator = initialPath[index - 1];

            if (separator == ':' || separator == '/')
            {
                drawerLength = index;
                initialFile = (STRPTR)(initialPath + index);
                break;
            }
            --index;
        }

        if (drawerLength == 0)
            initialFile = (STRPTR)initialPath;
        else
        {
            initialDrawer = (STRPTR)AllocVecTags(drawerLength + 1,
                                                 AVT_Type, MEMF_PRIVATE,
                                                 TAG_DONE);
            if (initialDrawer == NULL)
            {
                AvibeRequestShowError(
                    app, parentWindow,
                    MSG(MSG_NOT_ENOUGH_MEMORY_FOR_THE));
                return FALSE;
            }

            CopyMem(initialPath, initialDrawer, drawerLength);
            initialDrawer[drawerLength] = '\0';
        }
    }

    requester = MUI_AllocAslRequestTags(ASL_FileRequest,
        ASLFR_PrivateIDCMP, TRUE,
        TAG_DONE);
    if (requester == NULL)
    {
        if (initialDrawer != NULL)
            FreeVec(initialDrawer);
        AvibeRequestShowError(
            app, parentWindow,
            MSG(MSG_THE_FILE_REQUESTER_COULD_NOT_2));
        return FALSE;
    }

    AVIBE_LOG("REQ: ASL-Dialog blockiert, warte auf Auswahl (SleepWindow)\n");
    accepted = MUI_AslRequestTags(requester,
        ASLFR_Window, rawWindow,
        ASLFR_SleepWindow, TRUE,
        ASLFR_TitleText, save ? MSG(MSG_SAVE_FILE) : MSG(MSG_OPEN_FILE),
        ASLFR_InitialWidth, 800,
        ASLFR_InitialHeight, 500,
        ASLFR_DoSaveMode, save,
        ASLFR_InitialFile, initialFile,
        ASLFR_InitialDrawer,
        initialDrawer == NULL ? (STRPTR)"" : initialDrawer,
        ASLFR_RejectIcons, TRUE,
        TAG_DONE);
    AVIBE_LOG("REQ: ASL-Dialog zurueckgekehrt, Hauptfenster aufgeweckt\n");
    AvibeLogEvent("REQ: accepted", (ULONG)accepted);

    if (accepted)
    {
        fileRequester = (struct FileRequester *)requester;
        if (fileRequester->fr_File == NULL ||
            fileRequester->fr_File[0] == '\0')
            accepted = FALSE;
        else
        {
            ULONG drawerSize = fileRequester->fr_Drawer == NULL
                ? 0 : (ULONG)strlen(fileRequester->fr_Drawer);

            fileLength = (ULONG)strlen(fileRequester->fr_File);
            pathLength = drawerSize + fileLength + 2;
            path = (STRPTR)AllocVecTags(pathLength, AVT_Type, MEMF_PRIVATE,
                                        TAG_DONE);
            if (path == NULL)
            {
                AvibeRequestShowError(
                    app, parentWindow,
                    MSG(MSG_NOT_ENOUGH_MEMORY_FOR_THE));
                accepted = FALSE;
            }
            else
            {
                ULONG offset = 0;

                if (drawerSize != 0)
                {
                    CopyMem(fileRequester->fr_Drawer, path, drawerSize);
                    offset = drawerSize;
                    if (path[offset - 1] != ':' && path[offset - 1] != '/')
                        path[offset++] = '/';
                }
                CopyMem(fileRequester->fr_File, path + offset, fileLength);
                path[offset + fileLength] = '\0';
                *selectedPath = path;
            }
        }
    }

    AVIBE_LOG("REQ: ASL-Requester wird freigegeben\n");
    MUI_FreeAslRequest(requester);
    AVIBE_LOG("REQ: ASL-Requester freigegeben, Funktion kehrt zurueck\n");
    if (initialDrawer != NULL)
        FreeVec(initialDrawer);

    return accepted;
}
