#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <exec/memory.h>
#include <exec/exectags.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <dos/exall.h>
#include <dos/var.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>
#include <libraries/asl.h>
#include <mui/NListtree_mcc.h>
#include <mui/NListview_mcc.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "avibe_file.h"
#include "avibe_log.h"
#include "avibe_project.h"
#include "avibe_ui_state.h"
#include "avibe_workspace.h"

/*
 * MUIV_NListtree_Insert_PrevNode_Tail ist im Header als ((IPTR)-1) definiert;
 * IPTR kennt dieses SDK nicht. Der Wert ist -1 (ans Ende der Liste).
 */
#define AVIBE_NLISTTREE_PREV_TAIL ((ULONG)-1)

/*
 * Darstellung der Ordner im Baum: NList-Steuerzeichen vor dem Namen
 * (ESC P[RRGGBB] = Textfarbe, ESC b = fett). Zum Aendern nur dieses Makro
 * anpassen; leer lassen = Ordner wie Dateien.
 */
#define AVIBE_FOLDER_STYLE "\33P[3C78FF]\33b"

/* Eintrag beim Einlesen eines Ordners. */
struct AvibeItem
{
    char *name;
    BOOL isDir;
};

void AvibeProjectInit(struct AvibeProject *project)
{
    /* tree, treeView und app bleiben, wie sie das Layout gesetzt hat. */
    project->dir[0] = '\0';
    memset(&project->info, 0, sizeof(project->info));
    project->haveFile = FALSE;
    project->paths = NULL;
    project->isDir = NULL;
    project->nodes = NULL;
    project->count = 0;
    project->truncated = FALSE;
}

void AvibeProjectAttach(struct AvibeProject *project, Object *app)
{
    project->app = app;
    if (project->tree != NULL)
        DoMethod(project->tree, MUIM_Notify, MUIA_NListtree_DoubleClick,
                 MUIV_EveryTime, app, 2,
                 MUIM_Application_ReturnID, AVIBE_ID_PROJECT_JUMP);
}

static void FreeEntries(struct AvibeProject *project)
{
    ULONG i;

    if (project->paths != NULL)
    {
        for (i = 0; i < project->count; i++)
            if (project->paths[i] != NULL)
                FreeVec(project->paths[i]);
        FreeVec(project->paths);
    }
    if (project->isDir != NULL)
        FreeVec(project->isDir);
    if (project->nodes != NULL)
        FreeVec(project->nodes);
    project->paths = NULL;
    project->isDir = NULL;
    project->nodes = NULL;
    project->count = 0;
    project->truncated = FALSE;
}

static int CompareItems(const void *first, const void *second)
{
    const struct AvibeItem *a = (const struct AvibeItem *)first;
    const struct AvibeItem *b = (const struct AvibeItem *)second;

    return AvibeProjectNameCompare(a->name, a->isDir, b->name, b->isDir);
}

static char *CopyString(const char *text)
{
    ULONG length = (ULONG)strlen(text);
    char *copy = (char *)AllocVecTags(length + 1, AVT_Type, MEMF_PRIVATE,
                                      TAG_DONE);

    if (copy != NULL)
        memcpy(copy, text, length + 1);
    return copy;
}

/*
 * Diagnosemodus: Amiga-Variable AVIBE_TREEMODE (Shell: SetEnv AVIBE_TREEMODE 1)
 *   0 = Standard
 *   1 = Wurzel ohne TNF_OPEN, danach per MUIM_NListtree_Open oeffnen
 *   2 = Kinder mit ListNode LastInserted (-3) statt Elternzeiger
 *   3 = alle Kinder ohne TNF_LIST (flach, Ordner wie Dateien)
 *   4 = PrevNode Head (0) statt Tail
 *   5 = Ordner-Kinder ohne TNF_LIST nur beim ersten Eintrag
 */
static ULONG treeMode = 0;

static void ReadTreeMode(void)
{
    char value[16];

    treeMode = 0;
    if (GetVar("AVIBE_TREEMODE", value, sizeof(value), GVF_GLOBAL_ONLY) > 0)
        treeMode = (ULONG)atoi(value);
    AvibeLogEvent("PROJEKT: Diagnosemodus", treeMode);
}

/* Knoten in den Baum einfuegen; user 0 = kein Eintrag (Wurzel, Hinweis). */
static APTR InsertNode(struct AvibeProject *project, CONST_STRPTR name,
                       ULONG user, APTR parent, ULONG flags)
{
    ULONG listNode = (ULONG)parent;
    ULONG prevNode = AVIBE_NLISTTREE_PREV_TAIL;
    APTR result;

    if (parent != NULL)
    {
        if (treeMode == 2)
            listNode = (ULONG)-3;
        if (treeMode == 3)
            flags &= ~TNF_LIST;
        if (treeMode == 4)
            prevNode = 0;
    }

    /* Alle Parameter vor dem Aufruf protokollieren. */
#ifdef AVIBE_DEV
    {
        char line[160];

        snprintf(line, sizeof(line),
                 "PROJEKT: INSERT name=%s user=%lu list=%lu prev=%lu flags=%lu\n",
                 name, (unsigned long)user, (unsigned long)listNode,
                 (unsigned long)prevNode, (unsigned long)flags);
        AvibeLog(line, (ULONG)strlen(line));
    }
#endif

    /*
     * Der String-Konstruktor/-Destruktor des Baums behandelt User als
     * Zeiger (Totalabsturz beim Einfuegen und Beenden). Deshalb immer 0;
     * der Eintrag wird ueber project->nodes zugeordnet.
     */
    (void)user;
    result = (APTR)DoMethod(project->tree, MUIM_NListtree_Insert, name, 0,
                            listNode, prevNode, flags);
    AvibeLogEvent("PROJEKT: INSERT fertig, Knoten", (ULONG)result);
    return result;
}

/*
 * Ordner einlesen und unter parent in den Baum einfuegen (Unterordner
 * rekursiv). FALSE, wenn der Ordner nicht gelesen werden kann.
 */
static BOOL ScanFolder(struct AvibeProject *project, CONST_STRPTR folder,
                       APTR parent, LONG depth)
{
    APTR context;
    struct ExamineData *data;
    struct AvibeItem *items = NULL;
    ULONG count = 0, capacity = 0, i;

    AvibeLogEvent("PROJEKT: Ordner lesen, Tiefe", (ULONG)depth);
    context = ObtainDirContextTags(EX_StringNameInput, folder,
                                   EX_DataFields, EXF_NAME | EXF_TYPE,
                                   TAG_DONE);
    if (context == NULL)
        return FALSE;

    while ((data = ExamineDir(context)) != NULL)
    {
        BOOL isDir;

        if (AvibeProjectSkipName(data->Name))
            continue;
        if (EXD_IS_DIRECTORY(data))
            isDir = TRUE;
        else if (EXD_IS_FILE(data))
            isDir = FALSE;
        else
            continue;           /* Links u. a. bleiben aussen vor */

        /* Riesige Ordner nicht ganz einlesen. */
        if (count >= AVIBE_PROJECT_MAX_PER_FOLDER)
        {
            project->truncated = TRUE;
            break;
        }

        if (count == capacity)
        {
            ULONG newCapacity = capacity == 0 ? 64 : capacity * 2;
            struct AvibeItem *grown = (struct AvibeItem *)AllocVecTags(
                newCapacity * sizeof(*grown), AVT_Type, MEMF_PRIVATE, TAG_DONE);

            if (grown == NULL)
            {
                project->truncated = TRUE;
                break;
            }
            if (items != NULL)
            {
                memcpy(grown, items, count * sizeof(*grown));
                FreeVec(items);
            }
            items = grown;
            capacity = newCapacity;
        }

        items[count].name = CopyString(data->Name);
        if (items[count].name == NULL)
        {
            project->truncated = TRUE;
            break;
        }
        items[count].isDir = isDir;
        count++;
    }
    ReleaseDirContext(context);
    AvibeLogEvent("PROJEKT: Eintraege gelesen", count);

    if (count > 1)
        qsort(items, count, sizeof(items[0]), CompareItems);
    AVIBE_LOG("PROJEKT: sortiert\n");

    for (i = 0; i < count; i++)
    {
        char full[AVIBE_PROJECT_PATHLEN];
        char shown[AVIBE_PROJECT_PATHLEN + 16];
        APTR node;
        ULONG user = 0;

        if (project->truncated && project->count >= AVIBE_PROJECT_MAX_ENTRIES)
            break;
        if (project->count >= AVIBE_PROJECT_MAX_ENTRIES)
        {
            project->truncated = TRUE;
            break;
        }
        if (!AvibeProjectJoinPath(full, sizeof(full), folder, items[i].name))
        {
            project->truncated = TRUE;
            continue;
        }

        project->paths[project->count] = CopyString(full);
        if (project->paths[project->count] == NULL)
        {
            project->truncated = TRUE;
            break;
        }
        project->isDir[project->count] = items[i].isDir;
        project->count++;
        user = project->count;      /* Eintrag + 1 */

        AvibeLogEvent("PROJEKT: Insert vor, Eintrag", i);
        AvibeLogEvent("PROJEKT: Insert vor, ist Ordner", (ULONG)items[i].isDir);
        if (items[i].isDir)
            snprintf(shown, sizeof(shown), "%s%s", AVIBE_FOLDER_STYLE,
                     items[i].name);
        else
            snprintf(shown, sizeof(shown), "%s", items[i].name);
        node = InsertNode(project, shown, user, parent,
                          items[i].isDir ? TNF_LIST : 0);
        AvibeLogEvent("PROJEKT: Insert nach, Knoten", (ULONG)node);
        if (node == NULL)
            break;
        project->nodes[user - 1] = node;

        if (items[i].isDir && depth < AVIBE_PROJECT_MAX_DEPTH)
            ScanFolder(project, full, node, depth + 1);
    }

    AvibeLogEvent("PROJEKT: Ordner fertig, Eintraege gesamt", project->count);
    for (i = 0; i < count; i++)
        FreeVec(items[i].name);
    if (items != NULL)
        FreeVec(items);
    return TRUE;
}

/* Projektdatei im Ordner lesen (fehlt sie, bleibt info leer). */
static void LoadInfo(struct AvibeProject *project)
{
    char path[AVIBE_PROJECT_PATHLEN];
    STRPTR contents = NULL;
    ULONG length = 0;
    LONG dosError = 0;

    memset(&project->info, 0, sizeof(project->info));
    project->haveFile = FALSE;

    if (!AvibeProjectJoinPath(path, sizeof(path), project->dir,
                              AVIBE_PROJECT_FILE))
        return;
    if (!AvibeFileExists(path))
        return;
    if (AvibeFileRead(path, &contents, &length, &dosError))
    {
        AvibeProjectInfoParse(&project->info, contents, length);
        project->haveFile = TRUE;
        AvibeFileFree(contents);
    }
}

/* Baum aus project->dir neu aufbauen. */
static BOOL BuildTree(struct AvibeProject *project)
{
    char title[AVIBE_PROJECT_NAMELEN + 8];
    APTR root;

    AVIBE_LOG("PROJEKT: Baum aufbauen beginnt\n");
    FreeEntries(project);
    project->paths = (char **)AllocVecTags(
        AVIBE_PROJECT_MAX_ENTRIES * sizeof(char *),
        AVT_Type, MEMF_PRIVATE, AVT_ClearWithValue, 0, TAG_DONE);
    project->isDir = (BOOL *)AllocVecTags(
        AVIBE_PROJECT_MAX_ENTRIES * sizeof(BOOL),
        AVT_Type, MEMF_PRIVATE, AVT_ClearWithValue, 0, TAG_DONE);
    project->nodes = (APTR *)AllocVecTags(
        AVIBE_PROJECT_MAX_ENTRIES * sizeof(APTR),
        AVT_Type, MEMF_PRIVATE, AVT_ClearWithValue, 0, TAG_DONE);
    if (project->paths == NULL || project->isDir == NULL ||
        project->nodes == NULL)
    {
        FreeEntries(project);
        return FALSE;
    }

    /* Kein Quiet beim Aufbau: NListtree haengt damit beim Einfuegen von
       Kindknoten (Diagnose c6b7c0d). */
    DoMethod(project->tree, MUIM_NListtree_Clear, 0, 0);

    if (project->info.name[0] != '\0')
        snprintf(title, sizeof(title), "%s", project->info.name);
    else
        AvibeProjectFolderName(title, sizeof(title), project->dir);

    AVIBE_LOG("PROJEKT: Wurzel einfuegen\n");
    ReadTreeMode();
    root = InsertNode(project, title, 0, NULL,
                      treeMode == 1 ? TNF_LIST : (TNF_LIST | TNF_OPEN));
    AvibeLogEvent("PROJEKT: Wurzel eingefuegt, Knoten", (ULONG)root);
    if (root != NULL)
    {
        ScanFolder(project, project->dir, root, 1);
        if (treeMode == 1)
            DoMethod(project->tree, MUIM_NListtree_Open, 0, root, 0);
        if (project->truncated)
            InsertNode(project, "... (Liste gekuerzt)", 0, root, 0);
    }

    AvibeLogEvent("PROJEKT: Baum fertig, Eintraege", project->count);
    return root != NULL;
}

/* Ordnerpfad bereinigen: Leerraum und ein abschliessendes '/' entfernen. */
static void NormalizeDir(char *dest, ULONG size, CONST_STRPTR dir)
{
    ULONG length;

    AvibeProjectCleanText(dest, size, dir);
    length = (ULONG)strlen(dest);
    while (length > 0 && dest[length - 1] == ' ')
        dest[--length] = '\0';
    while (length > 1 && dest[length - 1] == '/')
        dest[--length] = '\0';
}

BOOL AvibeProjectOpen(struct AvibeProject *project, CONST_STRPTR dir)
{
    char clean[AVIBE_PROJECT_PATHLEN];
    char previous[AVIBE_PROJECT_PATHLEN];
    struct AvibeProjectInfo previousInfo;
    BOOL previousFile;
    APTR probe;

    if (project->tree == NULL || dir == NULL)
        return FALSE;

    AVIBE_LOG("PROJEKT: Oeffnen beginnt\n");
    NormalizeDir(clean, sizeof(clean), dir);
    if (clean[0] == '\0')
        return FALSE;

    /* Erst pruefen, ob der Ordner lesbar ist, bevor etwas veraendert wird. */
    probe = ObtainDirContextTags(EX_StringNameInput, clean,
                                 EX_DataFields, EXF_NAME, TAG_DONE);
    if (probe == NULL)
    {
        AVIBE_LOG("PROJEKT: Ordner nicht lesbar\n");
        return FALSE;
    }
    ReleaseDirContext(probe);

    snprintf(previous, sizeof(previous), "%s", project->dir);
    previousInfo = project->info;
    previousFile = project->haveFile;

    snprintf(project->dir, sizeof(project->dir), "%s", clean);
    LoadInfo(project);
    AVIBE_LOG("PROJEKT: Projektdatei gelesen\n");
    if (!BuildTree(project))
    {
        snprintf(project->dir, sizeof(project->dir), "%s", previous);
        project->info = previousInfo;
        project->haveFile = previousFile;
        return FALSE;
    }
    return TRUE;
}

BOOL AvibeProjectRefresh(struct AvibeProject *project)
{
    char dir[AVIBE_PROJECT_PATHLEN];

    if (project->dir[0] == '\0')
        return FALSE;
    snprintf(dir, sizeof(dir), "%s", project->dir);
    return AvibeProjectOpen(project, dir);
}

void AvibeProjectClose(struct AvibeProject *project)
{
    if (project->tree != NULL)
    {
        set(project->tree, MUIA_NList_Quiet, TRUE);
        DoMethod(project->tree, MUIM_NListtree_Clear, 0, 0);
        set(project->tree, MUIA_NList_Quiet, FALSE);
    }
    FreeEntries(project);
    project->dir[0] = '\0';
    memset(&project->info, 0, sizeof(project->info));
    project->haveFile = FALSE;
}

BOOL AvibeProjectSetInfo(struct AvibeProject *project, CONST_STRPTR name,
                         CONST_STRPTR make)
{
    struct AvibeProjectInfo wanted;
    char path[AVIBE_PROJECT_PATHLEN];
    char text[AVIBE_PROJECT_NAMELEN + AVIBE_PROJECT_MAKELEN + 32];
    LONG dosError = 0;

    if (project->dir[0] == '\0')
        return TRUE;

    memset(&wanted, 0, sizeof(wanted));
    AvibeProjectCleanText(wanted.name, sizeof(wanted.name), name);
    AvibeProjectCleanText(wanted.make, sizeof(wanted.make), make);

    if (strcmp(wanted.name, project->info.name) == 0 &&
        strcmp(wanted.make, project->info.make) == 0)
        return TRUE;

    /* Ohne Projektdatei und ohne Angaben gibt es nichts zu schreiben. */
    if (!project->haveFile && wanted.name[0] == '\0' && wanted.make[0] == '\0')
        return TRUE;

    if (!AvibeProjectJoinPath(path, sizeof(path), project->dir,
                              AVIBE_PROJECT_FILE))
        return FALSE;

    AvibeProjectInfoFormat(&wanted, text, sizeof(text));
    if (!AvibeFileWrite(path, text, &dosError))
        return FALSE;

    project->info = wanted;
    project->haveFile = TRUE;

    /* Der Name steht an der Wurzel des Baums. */
    AvibeProjectRefresh(project);
    return TRUE;
}

BOOL AvibeProjectHandle(struct AvibeProject *project, struct AvibeWorkspace *ws,
                        LONG returnID)
{
    ULONG node = 0;
    ULONG index;

    if (returnID != AVIBE_ID_PROJECT_JUMP)
        return FALSE;

    GetAttr(MUIA_NListtree_Active, project->tree, &node);
    if (node == 0 || (LONG)node < 0)
        return TRUE;

    for (index = 0; index < project->count; index++)
        if (project->nodes[index] == (APTR)node)
            break;
    if (index >= project->count)
        return TRUE;            /* Wurzel oder Hinweiszeile */
    if (project->isDir[index])
        return TRUE;            /* Ordner oeffnen/schliessen macht der Baum */

    if (!AvibeWorkspaceOpenPath(ws, project->paths[index], FALSE))
        AVIBE_LOG("PROJEKT: Datei konnte nicht geoeffnet werden\n");
    return TRUE;
}

BOOL AvibeProjectChooseFolder(Object *app, Object *window, CONST_STRPTR initial,
                              char *out, ULONG size)
{
    struct FileRequester *requester;
    ULONG rawWindow = 0;
    BOOL chosen = FALSE;

    if (window != NULL)
        GetAttr(MUIA_Window_Window, window, &rawWindow);

    requester = (struct FileRequester *)MUI_AllocAslRequestTags(ASL_FileRequest,
                                                                TAG_DONE);
    if (requester == NULL)
    {
        AvibeUiShowMessage(app, window, "Projekt oeffnen",
                           "Der Dateidialog konnte nicht erstellt werden.");
        return FALSE;
    }

    if (MUI_AslRequestTags(requester,
            ASLFR_Window, rawWindow,
            ASLFR_SleepWindow, TRUE,
            ASLFR_TitleText, "Projektordner waehlen",
            ASLFR_DrawersOnly, TRUE,
            ASLFR_InitialDrawer, (initial != NULL) ? initial : "",
            TAG_DONE))
    {
        if (requester->fr_Drawer != NULL && requester->fr_Drawer[0] != '\0')
        {
            snprintf(out, size, "%s", requester->fr_Drawer);
            chosen = TRUE;
        }
    }

    MUI_FreeAslRequest(requester);
    return chosen;
}

void AvibeProjectFree(struct AvibeProject *project)
{
    FreeEntries(project);
}
