/*
 * Projektassistent (siehe avibe_wizard.h).
 */

#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <exec/memory.h>
#include <exec/exectags.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>
#include <libraries/asl.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <stdio.h>
#include <string.h>

#include "avibe_file.h"
#include "avibe_log.h"
#include "avibe_project.h"
#include "avibe_projectfile.h"
#include "avibe_projectgen.h"
#include "avibe_ui_state.h"
#include "avibe_wizard.h"
#include "avibe_locale.h"
#include "avibe_msg.h"

#define AVIBE_WIZARD_FILELEN    16384

void AvibeWizardInit(struct AvibeWizard *wizard)
{
    memset(wizard, 0, sizeof(*wizard));
}

Object *AvibeWizardCreateWindow(struct AvibeWizard *wizard)
{
    Object *window, *nameString, *dirString, *typeCycle;
    Object *createButton, *cancelButton;
    static STRPTR templateNames[AVIBE_TEMPLATE_COUNT + 1];

    /* Reihenfolge wie AVIBE_TEMPLATE_* (leer, shell, mui, lib, amilib). */
    templateNames[0] = (STRPTR)MSG(MSG_EMPTY_PROJECT);
    templateNames[1] = (STRPTR)MSG(MSG_C_PROGRAM_SHELL);
    templateNames[2] = (STRPTR)MSG(MSG_MUI_APPLICATION);
    templateNames[3] = (STRPTR)MSG(MSG_LIBRARY_STATIC);
    templateNames[4] = (STRPTR)MSG(MSG_AMIGAOS_LIBRARY_LIBRARY);
    templateNames[5] = NULL;

    window = WindowObject,
        MUIA_Window_Title, MSG(MSG_NEW_PROJECT_2),
        MUIA_Window_ID, 0x5057495A /* 'PWIZ' */,
        MUIA_Window_Width, 560,
        WindowContents, VGroup,
            Child, TextObject,
                TextFrame,
                MUIA_Background, MUII_TextBack,
                MUIA_Text_PreParse, "\33c\33b",
                MUIA_Text_Contents, MSG(MSG_CREATE_NEW_PROJECT),
                MUIA_VertWeight, 0,
            End,
            Child, ColGroup(2),
                GroupFrame,
                Child, Label(MSG(MSG_PROJECT_NAME)),
                Child, nameString = StringObject,
                    StringFrame,
                    MUIA_String_MaxLen, AVIBE_PROJECT_NAMELEN,
                    MUIA_CycleChain, TRUE,
                End,
                Child, Label(MSG(MSG_CREATE_IN)),
                Child, PopaslObject,
                    MUIA_Popasl_Type, ASL_FileRequest,
                    ASLFR_DrawersOnly, TRUE,
                    ASLFR_TitleText, MSG(MSG_CHOOSE_PARENT_FOLDER),
                    MUIA_Popstring_String, dirString = StringObject,
                        StringFrame,
                        MUIA_String_MaxLen, AVIBE_WIZARD_DIRLEN,
                        MUIA_CycleChain, TRUE,
                    End,
                    MUIA_Popstring_Button, PopButton(MUII_PopDrawer),
                End,
                Child, Label(MSG(MSG_TEMPLATE)),
                Child, typeCycle = CycleObject,
                    MUIA_Cycle_Entries, templateNames,
                    MUIA_CycleChain, TRUE,
                End,
            End,
            Child, TextObject,
                MUIA_Text_Contents,
                MSG(MSG_A_FOLDER_WITH_THE_PROJECT),
                MUIA_VertWeight, 0,
            End,
            Child, HGroup,
                Child, createButton = SimpleButton(MSG(MSG_CREATE)),
                Child, HSpace(0),
                Child, cancelButton = SimpleButton(MSG(MSG_CANCEL)),
            End,
        End,
    End;

    if (window == NULL || nameString == NULL || dirString == NULL ||
        typeCycle == NULL || createButton == NULL || cancelButton == NULL)
    {
        if (window != NULL)
            MUI_DisposeObject(window);
        return NULL;
    }

    wizard->window = window;
    wizard->nameString = nameString;
    wizard->dirString = dirString;
    wizard->typeCycle = typeCycle;

    DoMethod(createButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_WIZARD_CREATE);
    DoMethod(cancelButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_WIZARD_CANCEL);
    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_WIZARD_CANCEL);
    return window;
}

void AvibeWizardAttach(struct AvibeWizard *wizard, Object *app)
{
    wizard->app = app;
}

void AvibeWizardShow(struct AvibeWizard *wizard, CONST_STRPTR initialDir)
{
    if (wizard->window == NULL)
        return;

    set(wizard->nameString, MUIA_String_Contents, "");
    set(wizard->dirString, MUIA_String_Contents,
        initialDir != NULL ? initialDir : "");
    set(wizard->typeCycle, MUIA_Cycle_Active, AVIBE_TEMPLATE_SHELL);
    set(wizard->window, MUIA_Window_Open, TRUE);
    DoMethod(wizard->window, MUIM_Window_ToFront);
    set(wizard->window, MUIA_Window_ActiveObject, wizard->nameString);
}

/* Ordnername aus dem Projektnamen: Zeichen, die AmigaDOS in Namen nicht
   moechte, entfallen; Leerraum an den Enden auch. */
static void FolderFromName(char *out, ULONG size, const char *name)
{
    ULONG length = 0;

    if (size == 0)
        return;
    while (*name == ' ')
        name++;
    while (*name != '\0' && length + 1 < size)
    {
        char c = *name++;

        if (c == ':' || c == '/' || c == '"' || c == '#' || c == '?' ||
            c == '*' || c == '(' || c == ')' || c == '|' || c == '%')
            continue;
        out[length++] = c;
    }
    while (length > 0 && out[length - 1] == ' ')
        length--;
    out[length] = '\0';
}

static void Fail(struct AvibeWizard *wizard, CONST_STRPTR message)
{
    AvibeUiShowMessage(wizard->app, wizard->window, MSG(MSG_NEW_PROJECT_2), message);
}

/* Datei schreiben, falls es sie nicht schon gibt. */
static BOOL WriteNew(CONST_STRPTR dir, CONST_STRPTR relative, CONST_STRPTR text)
{
    char path[AVIBE_PROJECT_PATHLEN];
    LONG dosError = 0;

    if (!AvibeProjectJoinPath(path, sizeof(path), dir, relative))
        return FALSE;
    if (AvibeFileExists(path))
        return TRUE;
    return AvibeFileWrite(path, text, &dosError);
}

static BOOL CreateProject(struct AvibeWizard *wizard, char *created,
                          ULONG createdSize)
{
    ULONG rawNameValue = 0, rawDirValue = 0;
    const char *rawName, *rawDir;
    ULONG typeIndex = 0, i, count;
    char name[AVIBE_PROJECT_NAMELEN];
    char folder[AVIBE_PROJECT_NAMELEN];
    char parent[AVIBE_WIZARD_DIRLEN];
    char dir[AVIBE_PROJECT_PATHLEN];
    char sub[AVIBE_PROJECT_PATHLEN];
    char relative[AVIBE_PROJECT_PATHLEN];
    struct AvibeProjectInfo info;
    char *text;
    BOOL ok = FALSE;
    ULONG length;

    GetAttr(MUIA_String_Contents, wizard->nameString, &rawNameValue);
    GetAttr(MUIA_String_Contents, wizard->dirString, &rawDirValue);
    GetAttr(MUIA_Cycle_Active, wizard->typeCycle, &typeIndex);
    rawName = (const char *)rawNameValue;
    rawDir = (const char *)rawDirValue;

    AvibeProjectCleanText(name, sizeof(name), rawName != NULL ? rawName : "");
    FolderFromName(folder, sizeof(folder), name);
    AvibeProjectCleanText(parent, sizeof(parent), rawDir != NULL ? rawDir : "");
    length = (ULONG)strlen(parent);
    while (length > 0 && parent[length - 1] == ' ')
        parent[--length] = '\0';
    while (length > 1 && parent[length - 1] == '/')
        parent[--length] = '\0';

    if (folder[0] == '\0')
    {
        Fail(wizard, MSG(MSG_PLEASE_ENTER_A_PROJECT_NAME));
        return FALSE;
    }
    if (parent[0] == '\0' || !AvibeFileExists(parent))
    {
        Fail(wizard, MSG(MSG_THE_FOLDER_IN_WHICH_THE));
        return FALSE;
    }
    if (typeIndex >= AVIBE_TEMPLATE_COUNT)
        typeIndex = AVIBE_TEMPLATE_EMPTY;

    if (!AvibeProjectJoinPath(dir, sizeof(dir), parent, folder) ||
        !AvibeProjectJoinPath(sub, sizeof(sub), dir, AVIBE_PROJECT_FILE))
    {
        Fail(wizard, MSG(MSG_THE_PATH_IS_TOO_LONG));
        return FALSE;
    }
    if (AvibeFileExists(sub))
    {
        Fail(wizard, MSG(MSG_THERE_IS_ALREADY_A_PROJECT));
        return FALSE;
    }

    /* Ordner anlegen: Projekt, src, inc. */
    if (!AvibeFileMakeDir(dir))
    {
        Fail(wizard, MSG(MSG_THE_PROJECT_FOLDER_CANNOT_BE));
        return FALSE;
    }
    AVIBE_LOG("WIZARD: Projektordner angelegt\n");
    if (!AvibeProjectJoinPath(sub, sizeof(sub), dir, "src") ||
        !AvibeFileMakeDir(sub) ||
        !AvibeProjectJoinPath(sub, sizeof(sub), dir, "inc") ||
        !AvibeFileMakeDir(sub))
    {
        Fail(wizard, MSG(MSG_SRC_AND_INC_CANNOT_BE));
        return FALSE;
    }

    memset(&info, 0, sizeof(info));
    AvibeProjectCleanText(info.name, sizeof(info.name), name);
    snprintf(info.make, sizeof(info.make), "make");
    snprintf(info.type, sizeof(info.type), "%s", AvibeTemplateKey(typeIndex));
    AvibeGenTargetName(info.target, sizeof(info.target), folder);

    text = (char *)AllocVecTags(AVIBE_WIZARD_FILELEN, AVT_Type, MEMF_PRIVATE,
                                TAG_DONE);
    if (text == NULL)
    {
        Fail(wizard, MSG(MSG_NOT_ENOUGH_MEMORY));
        return FALSE;
    }

    AvibeProjectInfoFormat(&info, text, AVIBE_WIZARD_FILELEN);
    if (!WriteNew(dir, AVIBE_PROJECT_FILE, text))
    {
        Fail(wizard, MSG(MSG_AVIBE_PROJECT_CANNOT_BE_WRITTEN));
        goto done;
    }

    count = AvibeGenSourceCount(typeIndex);
    for (i = 0; i < count; i++)
    {
        length = AvibeGenSource(typeIndex, i, info.name, info.target,
                                relative, sizeof(relative), text,
                                AVIBE_WIZARD_FILELEN);
        if (length == 0 || !WriteNew(dir, relative, text))
        {
            Fail(wizard, MSG(MSG_A_SOURCE_FILE_OF_THE));
            goto done;
        }
    }
    AVIBE_LOG("WIZARD: Quelldateien geschrieben\n");

    if (!AvibeProjectWriteMakefile(dir, &info))
    {
        Fail(wizard, MSG(MSG_THE_MAKEFILE_CANNOT_BE_WRITTEN));
        goto done;
    }
    AVIBE_LOG("WIZARD: Makefile geschrieben\n");

    snprintf(created, createdSize, "%s", dir);
    ok = TRUE;

done:
    FreeVec(text);
    return ok;
}

BOOL AvibeWizardHandle(struct AvibeWizard *wizard, LONG returnID,
                       char *created, ULONG createdSize)
{
    if (createdSize > 0)
        created[0] = '\0';

    switch (returnID)
    {
        case AVIBE_ID_WIZARD_CREATE:
            if (CreateProject(wizard, created, createdSize))
                set(wizard->window, MUIA_Window_Open, FALSE);
            return TRUE;

        case AVIBE_ID_WIZARD_CANCEL:
            set(wizard->window, MUIA_Window_Open, FALSE);
            return TRUE;

        default:
            return FALSE;
    }
}
