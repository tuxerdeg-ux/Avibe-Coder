/*
 * Fenster "Gehe zu Zeile" (siehe avibe_gotowin.h).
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
#include <stdlib.h>
#include <string.h>

#include "avibe_editcmd.h"
#include "avibe_nav.h"
#include "avibe_gotowin.h"
#include "avibe_locale.h"
#include "avibe_msg.h"

void AvibeGotoWinInit(struct AvibeGotoWin *g)
{
    memset(g, 0, sizeof(*g));
}

Object *AvibeGotoWinCreate(struct AvibeGotoWin *g)
{
    Object *window, *lineString, *prompt, *okButton, *cancelButton;

    window = WindowObject,
        MUIA_Window_Title, MSG(MSG_GOTO_LINE_TITLE),
        MUIA_Window_ID, 0x4754574E /* 'GTWN' */,
        MUIA_Window_Width, 320,
        WindowContents, VGroup,
            Child, prompt = TextObject,
                TextFrame,
                MUIA_Background, MUII_TextBack,
                MUIA_Text_Contents, "",
                MUIA_VertWeight, 0,
            End,
            Child, lineString = StringObject,
                StringFrame,
                MUIA_String_MaxLen, 12,
                MUIA_String_Accept, "0123456789",
                MUIA_CycleChain, TRUE,
            End,
            Child, HGroup,
                Child, okButton = SimpleButton(MSG(MSG_OK)),
                Child, HSpace(0),
                Child, cancelButton = SimpleButton(MSG(MSG_CANCEL)),
            End,
        End,
    End;

    if (window == NULL || lineString == NULL || prompt == NULL ||
        okButton == NULL || cancelButton == NULL)
    {
        if (window != NULL)
            MUI_DisposeObject(window);
        return NULL;
    }

    g->window = window;
    g->lineString = lineString;
    g->prompt = prompt;

    DoMethod(okButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_GOTO_OK);
    DoMethod(lineString, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_GOTO_OK);
    DoMethod(cancelButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_GOTO_CANCEL);
    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_GOTO_CANCEL);
    return window;
}

void AvibeGotoWinAttach(struct AvibeGotoWin *g, Object *app)
{
    g->app = app;
}

void AvibeGotoWinShow(struct AvibeGotoWin *g, struct AvibeWorkspace *ws)
{
    Object *editor = AvibeWorkspaceActiveEditor(ws);
    char text[96];
    char number[16];

    if (g->window == NULL || editor == NULL)
        return;

    snprintf(text, sizeof(text), MSG(MSG_GOTO_LINE_PROMPT),
             (unsigned long)AvibeEditLineCount(editor));
    snprintf(number, sizeof(number), "%lu",
             (unsigned long)AvibeEditCursorLine(editor));
    set(g->prompt, MUIA_Text_Contents, text);
    set(g->lineString, MUIA_String_Contents, number);
    set(g->window, MUIA_Window_Open, TRUE);
    IDoMethod(g->window, MUIM_Window_ToFront);
    set(g->window, MUIA_Window_ActiveObject, g->lineString);
}

BOOL AvibeGotoWinHandle(struct AvibeGotoWin *g, struct AvibeWorkspace *ws,
                        LONG returnID)
{
    if (returnID != AVIBE_ID_GOTO_OK && returnID != AVIBE_ID_GOTO_CANCEL)
        return FALSE;

    if (returnID == AVIBE_ID_GOTO_OK)
    {
        STRPTR contents = NULL;
        Object *editor = AvibeWorkspaceActiveEditor(ws);

        get(g->lineString, MUIA_String_Contents, &contents);
        if (editor != NULL && contents != NULL && contents[0] != '\0')
        {
            AvibeNavRemember(ws);
            AvibeEditGotoLine(editor, (ULONG)strtoul(contents, NULL, 10));
        }
        set(g->window, MUIA_Window_Open, FALSE);
        if (editor != NULL && ws->window != NULL)
            set(ws->window, MUIA_Window_ActiveObject, editor);
    }
    else
        set(g->window, MUIA_Window_Open, FALSE);
    return TRUE;
}
