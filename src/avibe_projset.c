/*
 * Projekteinstellungen (siehe avibe_projset.h).
 */

#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <string.h>

#include "avibe_locale.h"
#include "avibe_msg.h"
#include "avibe_projset.h"
#include "avibe_ui_state.h"

void AvibeProjSetInit(struct AvibeProjSet *ps)
{
    memset(ps, 0, sizeof(*ps));
}

static Object *Field(ULONG maxLen)
{
    return StringObject,
        StringFrame,
        MUIA_String_MaxLen, maxLen,
        MUIA_CycleChain, TRUE,
    End;
}

Object *AvibeProjSetCreate(struct AvibeProjSet *ps)
{
    Object *window, *okButton, *cancelButton;

    ps->name = Field(AVIBE_PROJECT_NAMELEN);
    ps->make = Field(AVIBE_PROJECT_MAKELEN);
    ps->target = Field(AVIBE_PROJECT_TARGETLEN);
    ps->compiler = Field(AVIBE_PROJECT_TARGETLEN);
    ps->stdflags = Field(AVIBE_PROJECT_FLAGSLEN);
    ps->cflags = Field(AVIBE_PROJECT_FLAGSLEN);
    ps->ldflags = Field(AVIBE_PROJECT_FLAGSLEN);

    window = WindowObject,
        MUIA_Window_Title, MSG(MSG_PROJECT_SETTINGS_TITLE),
        MUIA_Window_ID, 0x50524F53 /* 'PROS' */,
        MUIA_Window_Width, 560,
        WindowContents, VGroup,
            Child, ColGroup(2),
                Child, Label(MSG(MSG_PS_NAME)), Child, ps->name,
                Child, Label(MSG(MSG_PS_TARGET)), Child, ps->target,
                Child, Label(MSG(MSG_PS_MAKE)), Child, ps->make,
                Child, Label(MSG(MSG_PS_COMPILER)), Child, ps->compiler,
                Child, Label(MSG(MSG_PS_STDFLAGS)), Child, ps->stdflags,
                Child, Label(MSG(MSG_PS_CFLAGS)), Child, ps->cflags,
                Child, Label(MSG(MSG_PS_LDFLAGS)), Child, ps->ldflags,
            End,
            Child, TextObject,
                MUIA_Text_Contents, MSG(MSG_PS_HINT),
                MUIA_VertWeight, 0,
            End,
            Child, HGroup,
                Child, okButton = SimpleButton(MSG(MSG_OK)),
                Child, HSpace(0),
                Child, cancelButton = SimpleButton(MSG(MSG_CANCEL)),
            End,
        End,
    End;

    if (window == NULL || ps->name == NULL || ps->make == NULL ||
        ps->target == NULL || ps->compiler == NULL || ps->stdflags == NULL ||
        ps->cflags == NULL || ps->ldflags == NULL ||
        okButton == NULL || cancelButton == NULL)
    {
        if (window != NULL)
            MUI_DisposeObject(window);
        return NULL;
    }

    ps->window = window;
    DoMethod(okButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_PROJSET_OK);
    DoMethod(cancelButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_PROJSET_CANCEL);
    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_PROJSET_CANCEL);
    return window;
}

void AvibeProjSetAttach(struct AvibeProjSet *ps, Object *app)
{
    ps->app = app;
}

void AvibeProjSetShow(struct AvibeProjSet *ps, struct AvibeProject *project)
{
    if (ps->window == NULL)
        return;
    if (project->dir[0] == '\0')
    {
        AvibeUiShowMessage(ps->app, NULL, MSG(MSG_PROJECT_SETTINGS_TITLE),
                           MSG(MSG_NO_PROJECT_IS_OPEN));
        return;
    }

    set(ps->name, MUIA_String_Contents, project->info.name);
    set(ps->target, MUIA_String_Contents, project->info.target);
    set(ps->make, MUIA_String_Contents, project->info.make);
    set(ps->compiler, MUIA_String_Contents, project->info.compiler);
    set(ps->stdflags, MUIA_String_Contents, project->info.stdflags);
    set(ps->cflags, MUIA_String_Contents, project->info.cflags);
    set(ps->ldflags, MUIA_String_Contents, project->info.ldflags);
    set(ps->window, MUIA_Window_Open, TRUE);
    IDoMethod(ps->window, MUIM_Window_ToFront);
}

static void Fetch(Object *string, char *dest, ULONG size)
{
    STRPTR contents = NULL;

    get(string, MUIA_String_Contents, &contents);
    AvibeProjectCleanText(dest, size, contents != NULL ? contents : "");
}

BOOL AvibeProjSetHandle(struct AvibeProjSet *ps, struct AvibeProject *project,
                        LONG returnID)
{
    if (returnID != AVIBE_ID_PROJSET_OK && returnID != AVIBE_ID_PROJSET_CANCEL)
        return FALSE;

    if (returnID == AVIBE_ID_PROJSET_OK)
    {
        struct AvibeProjectInfo edited = project->info;

        Fetch(ps->name, edited.name, sizeof(edited.name));
        Fetch(ps->target, edited.target, sizeof(edited.target));
        Fetch(ps->make, edited.make, sizeof(edited.make));
        Fetch(ps->compiler, edited.compiler, sizeof(edited.compiler));
        Fetch(ps->stdflags, edited.stdflags, sizeof(edited.stdflags));
        Fetch(ps->cflags, edited.cflags, sizeof(edited.cflags));
        Fetch(ps->ldflags, edited.ldflags, sizeof(edited.ldflags));

        if (!AvibeProjectSetFullInfo(project, &edited))
            AvibeUiShowMessage(ps->app, ps->window,
                               MSG(MSG_PROJECT_SETTINGS_TITLE),
                               MSG(MSG_AVIBE_PROJECT_COULD_NOT_BE));
    }
    set(ps->window, MUIA_Window_Open, FALSE);
    return TRUE;
}
