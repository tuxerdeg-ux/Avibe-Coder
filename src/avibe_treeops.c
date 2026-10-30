/*
 * Dateioperationen im Projektbaum (siehe avibe_treeops.h).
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
#include <string.h>

#include "avibe_file.h"
#include "avibe_log.h"
#include "avibe_projectfile.h"
#include "avibe_treeops.h"
#include "avibe_ui_state.h"

#define AVIBE_TREEOPS_NAMELEN 100

void AvibeTreeOpsInit(struct AvibeTreeOps *ops)
{
    memset(ops, 0, sizeof(*ops));
}

Object *AvibeTreeOpsCreateWindow(struct AvibeTreeOps *ops)
{
    Object *window, *nameString, *prompt, *okButton, *cancelButton;

    window = WindowObject,
        MUIA_Window_Title, "Projektbaum",
        MUIA_Window_ID, 0x5054524F /* 'PTRO' */,
        MUIA_Window_Width, 480,
        WindowContents, VGroup,
            Child, prompt = TextObject,
                TextFrame,
                MUIA_Background, MUII_TextBack,
                MUIA_Text_Contents, "",
                MUIA_VertWeight, 0,
            End,
            Child, nameString = StringObject,
                StringFrame,
                MUIA_String_MaxLen, AVIBE_TREEOPS_NAMELEN + 1,
                MUIA_CycleChain, TRUE,
            End,
            Child, HGroup,
                Child, okButton = SimpleButton("OK"),
                Child, HSpace(0),
                Child, cancelButton = SimpleButton("Abbrechen"),
            End,
        End,
    End;

    if (window == NULL || nameString == NULL || prompt == NULL ||
        okButton == NULL || cancelButton == NULL)
    {
        if (window != NULL)
            MUI_DisposeObject(window);
        return NULL;
    }

    ops->window = window;
    ops->nameString = nameString;
    ops->prompt = prompt;

    DoMethod(okButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_TREEOPS_OK);
    DoMethod(nameString, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_TREEOPS_OK);
    DoMethod(cancelButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_TREEOPS_CANCEL);
    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_TREEOPS_CANCEL);
    return window;
}

void AvibeTreeOpsAttach(struct AvibeTreeOps *ops, Object *app)
{
    ops->app = app;
}

static void Fail(struct AvibeTreeOps *ops, CONST_STRPTR message)
{
    AvibeUiShowMessage(ops->app, ops->window, "Projektbaum", message);
}

/* Zielordner fuer "Neu": gewaehlter Ordner, Ordner der gewaehlten Datei,
   sonst der Projektordner. */
static void TargetFolder(struct AvibeProject *project, char *out, ULONG size)
{
    char entry[AVIBE_PROJECT_PATHLEN];
    BOOL isDir = FALSE;

    if (AvibeProjectActiveEntry(project, entry, sizeof(entry), &isDir))
    {
        if (isDir)
            snprintf(out, size, "%s", entry);
        else
            AvibeProjectParentPath(out, size, entry);
    }
    else
        snprintf(out, size, "%s", project->dir);
}

void AvibeTreeOpsBegin(struct AvibeTreeOps *ops, struct AvibeProject *project,
                       ULONG mode)
{
    char text[AVIBE_PROJECT_PATHLEN + 80];
    CONST_STRPTR title;
    CONST_STRPTR initial = "";

    if (ops->window == NULL)
        return;
    if (project->dir[0] == '\0')
    {
        AvibeUiShowMessage(ops->app, NULL, "Projektbaum",
                           "Es ist kein Projekt geoeffnet.");
        return;
    }

    ops->mode = mode;
    ops->oldPath[0] = '\0';
    ops->folder[0] = '\0';

    if (mode == AVIBE_TREEOPS_RENAME)
    {
        BOOL isDir = FALSE;

        if (!AvibeProjectActiveEntry(project, ops->oldPath,
                                     sizeof(ops->oldPath), &isDir))
        {
            AvibeUiShowMessage(ops->app, NULL, "Umbenennen",
                               "Bitte zuerst im Projektbaum einen Eintrag "
                               "waehlen.");
            return;
        }
        title = isDir ? "Ordner umbenennen" : "Datei umbenennen";
        initial = AvibeProjectBaseName(ops->oldPath);
        snprintf(text, sizeof(text), "Neuer Name fuer \"%s\":", initial);
    }
    else
    {
        TargetFolder(project, ops->folder, sizeof(ops->folder));
        title = mode == AVIBE_TREEOPS_NEWFILE ? "Neue Datei" : "Neuer Ordner";
        snprintf(text, sizeof(text), "%s in %s:",
                 mode == AVIBE_TREEOPS_NEWFILE ? "Name der neuen Datei"
                                               : "Name des neuen Ordners",
                 ops->folder);
    }

    set(ops->window, MUIA_Window_Title, title);
    set(ops->prompt, MUIA_Text_Contents, text);
    set(ops->nameString, MUIA_String_Contents, initial);
    set(ops->window, MUIA_Window_Open, TRUE);
    DoMethod(ops->window, MUIM_Window_ToFront);
    set(ops->window, MUIA_Window_ActiveObject, ops->nameString);
}

/* TRUE, wenn ein offenes Dokument die Datei oder etwas darunter ist. */
static BOOL AnyDocumentAffected(struct AvibeWorkspace *ws, CONST_STRPTR path,
                                BOOL isDir)
{
    ULONG i;

    for (i = 0; i < ws->count; i++)
    {
        CONST_STRPTR docPath = ws->docs[i]->path;

        if (docPath == NULL)
            continue;
        if (AvibeFileIsSame(docPath, path))
            return TRUE;
        if (isDir && AvibeProjectIsInside(docPath, path))
            return TRUE;
    }
    return FALSE;
}

/* Pfad der zugehoerigen .info-Datei; FALSE, wenn es keine gibt. */
static BOOL InfoPath(char *out, ULONG size, CONST_STRPTR path)
{
    snprintf(out, size, "%s.info", path);
    return AvibeFileExists(out);
}

static void RefreshTree(struct AvibeProject *project)
{
    if (!AvibeProjectRefresh(project))
        AVIBE_LOG("PROJEKT: Baum konnte nicht aktualisiert werden\n");
}

static BOOL DoCreate(struct AvibeTreeOps *ops, struct AvibeProject *project,
                     struct AvibeWorkspace *ws, CONST_STRPTR name)
{
    char path[AVIBE_PROJECT_PATHLEN];
    LONG dosError = 0;

    if (!AvibeProjectJoinPath(path, sizeof(path), ops->folder, name))
    {
        Fail(ops, "Der Pfad ist zu lang.");
        return FALSE;
    }
    if (AvibeFileExists(path))
    {
        Fail(ops, "Es gibt dort schon eine Datei oder einen Ordner mit "
                  "diesem Namen.");
        return FALSE;
    }

    if (ops->mode == AVIBE_TREEOPS_NEWDIR)
    {
        if (!AvibeFileMakeDir(path))
        {
            Fail(ops, "Der Ordner konnte nicht angelegt werden.");
            return FALSE;
        }
        RefreshTree(project);
    }
    else
    {
        if (!AvibeFileWrite(path, "", &dosError))
        {
            AvibeUiShowFileError(ops->app, ops->window, "Neue Datei", path,
                                 dosError);
            return FALSE;
        }
        RefreshTree(project);
        AvibeWorkspaceOpenPath(ws, path, FALSE);
    }
    return TRUE;
}

static BOOL DoRename(struct AvibeTreeOps *ops, struct AvibeProject *project,
                     struct AvibeWorkspace *ws, CONST_STRPTR name)
{
    char parent[AVIBE_PROJECT_PATHLEN];
    char path[AVIBE_PROJECT_PATHLEN];
    char oldInfo[AVIBE_PROJECT_PATHLEN + 8];
    char newInfo[AVIBE_PROJECT_PATHLEN + 8];
    BOOL hasInfo;

    if (strcmp(AvibeProjectBaseName(ops->oldPath), name) == 0)
        return TRUE;                       /* nichts zu tun */

    AvibeProjectParentPath(parent, sizeof(parent), ops->oldPath);
    if (!AvibeProjectJoinPath(path, sizeof(path), parent, name))
    {
        Fail(ops, "Der Pfad ist zu lang.");
        return FALSE;
    }
    if (AvibeFileExists(path))
    {
        Fail(ops, "Es gibt dort schon eine Datei oder einen Ordner mit "
                  "diesem Namen.");
        return FALSE;
    }
    if (AnyDocumentAffected(ws, ops->oldPath, TRUE))
    {
        Fail(ops, "Die Datei (oder eine Datei darin) ist im Editor offen. "
                  "Bitte zuerst schliessen.");
        return FALSE;
    }

    hasInfo = InfoPath(oldInfo, sizeof(oldInfo), ops->oldPath);
    if (!AvibeFileRename(ops->oldPath, path))
    {
        Fail(ops, "Das Umbenennen ist fehlgeschlagen.");
        return FALSE;
    }
    if (hasInfo)
    {
        snprintf(newInfo, sizeof(newInfo), "%s.info", path);
        (void)AvibeFileRename(oldInfo, newInfo);
    }
    RefreshTree(project);
    return TRUE;
}

BOOL AvibeTreeOpsHandle(struct AvibeTreeOps *ops, struct AvibeProject *project,
                        struct AvibeWorkspace *ws, LONG returnID)
{
    char name[AVIBE_TREEOPS_NAMELEN + 2];
    STRPTR contents = NULL;
    BOOL ok;

    switch (returnID)
    {
        case AVIBE_ID_TREEOPS_CANCEL:
            set(ops->window, MUIA_Window_Open, FALSE);
            return TRUE;

        case AVIBE_ID_TREEOPS_OK:
            break;

        default:
            return FALSE;
    }

    GetAttr(MUIA_String_Contents, ops->nameString, (ULONG *)&contents);
    snprintf(name, sizeof(name), "%s", contents != NULL ? contents : "");
    if (!AvibeProjectValidName(name))
    {
        Fail(ops, "Der Name ist ungueltig. Erlaubt sind 1 bis 100 Zeichen "
                  "ohne : / \" # ? * ( ) | % und ohne Leerzeichen am Rand.");
        return TRUE;
    }
    if (project->dir[0] == '\0')
    {
        set(ops->window, MUIA_Window_Open, FALSE);
        return TRUE;
    }

    if (ops->mode == AVIBE_TREEOPS_RENAME)
        ok = DoRename(ops, project, ws, name);
    else
        ok = DoCreate(ops, project, ws, name);
    if (ok)
        set(ops->window, MUIA_Window_Open, FALSE);
    return TRUE;
}

void AvibeTreeOpsDelete(struct AvibeTreeOps *ops, struct AvibeProject *project,
                        struct AvibeWorkspace *ws)
{
    char path[AVIBE_PROJECT_PATHLEN];
    char info[AVIBE_PROJECT_PATHLEN + 8];
    BOOL isDir = FALSE;
    BOOL hasInfo;

    if (project->dir[0] == '\0')
    {
        AvibeUiShowMessage(ops->app, NULL, "Projektbaum",
                           "Es ist kein Projekt geoeffnet.");
        return;
    }
    if (!AvibeProjectActiveEntry(project, path, sizeof(path), &isDir))
    {
        AvibeUiShowMessage(ops->app, NULL, "Loeschen",
                           "Bitte zuerst im Projektbaum einen Eintrag waehlen.");
        return;
    }
    if (AnyDocumentAffected(ws, path, isDir))
    {
        AvibeUiShowMessage(ops->app, NULL, "Loeschen",
                           "Die Datei (oder eine Datei darin) ist im Editor "
                           "offen. Bitte zuerst schliessen.");
        return;
    }
    if (MUI_Request(ops->app, NULL, 0, "Loeschen", "_Loeschen|*_Abbrechen",
                    "%s \"%s\" endgueltig loeschen?",
                    isDir ? "Ordner" : "Datei",
                    AvibeProjectBaseName(path)) != 1)
        return;

    hasInfo = InfoPath(info, sizeof(info), path);
    if (!AvibeFileDelete(path))
    {
        AvibeUiShowMessage(ops->app, NULL, "Loeschen",
                           isDir ? "Der Ordner konnte nicht geloescht werden. "
                                   "Er muss leer sein."
                                 : "Die Datei konnte nicht geloescht werden.");
        return;
    }
    if (hasInfo)
        (void)AvibeFileDelete(info);
    RefreshTree(project);
}
