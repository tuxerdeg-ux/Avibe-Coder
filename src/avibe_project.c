#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <exec/memory.h>
#include <exec/exectags.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <dos/exall.h>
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
#include "avibe_menu.h"
#include "avibe_prefs.h"
#include "avibe_project.h"
#include "avibe_recent.h"
#include "avibe_projectgen.h"
#include "avibe_ui_state.h"
#include "avibe_workspace.h"
#include "avibe_locale.h"
#include "avibe_msg.h"

/*
 * MUIV_NListtree_Insert_PrevNode_Tail ist im Header als ((IPTR)-1) definiert;
 * IPTR kennt dieses SDK nicht. Der Wert ist -1 (ans Ende der Liste).
 */
#define AVIBE_NLISTTREE_PREV_TAIL ((ULONG)-1)
#ifndef MUIV_NListtree_GetEntry_Position_Parent
#define MUIV_NListtree_GetEntry_Position_Parent ((ULONG)-5)
#endif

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

static Object *ContextItem(struct AvibeProject *project, CONST_STRPTR title,
                           ULONG id)
{
    Object *item = MenuitemObject,
        MUIA_Menuitem_Title, title,
        MUIA_UserData, id,
    End;

    if (item != NULL && project->app != NULL)
        DoMethod(item, MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
                 project->app, 2, MUIM_Application_ReturnID, id);
    return item;
}

void AvibeProjectCreateContextMenu(struct AvibeProject *project)
{
    Object *strip, *menu;
    Object *newFile, *newDir, *renameItem, *deleteItem, *refresh, *search;

    if (project->tree == NULL || project->app == NULL ||
        project->contextMenu != NULL)
        return;

    newFile = ContextItem(project, MSG(MSG_NEW_FILE), AVIBE_MENU_TREE_NEWFILE);
    newDir = ContextItem(project, MSG(MSG_NEW_FOLDER), AVIBE_MENU_TREE_NEWDIR);
    renameItem = ContextItem(project, MSG(MSG_RENAME), AVIBE_MENU_TREE_RENAME);
    deleteItem = ContextItem(project, MSG(MSG_DELETE), AVIBE_MENU_TREE_DELETE);
    refresh = ContextItem(project, MSG(MSG_REFRESH), AVIBE_MENU_PROJECT_REFRESH);
    search = ContextItem(project, MSG(MSG_SEARCH_IN_PROJECT_2), AVIBE_MENU_FINDPROJECT);
    menu = MenuObjectT(MSG(MSG_PROJECT)),
        End;
    if (newFile == NULL || newDir == NULL || renameItem == NULL || deleteItem == NULL ||
        refresh == NULL || search == NULL || menu == NULL)
    {
        Object *all[] = { newFile, newDir, renameItem, deleteItem, refresh, search, menu };
        ULONG i;

        for (i = 0; i < sizeof(all) / sizeof(all[0]); i++)
            if (all[i] != NULL)
                MUI_DisposeObject(all[i]);
        return;
    }
    DoMethod(menu, OM_ADDMEMBER, newFile);
    DoMethod(menu, OM_ADDMEMBER, newDir);
    DoMethod(menu, OM_ADDMEMBER, renameItem);
    DoMethod(menu, OM_ADDMEMBER, deleteItem);
    DoMethod(menu, OM_ADDMEMBER, refresh);
    DoMethod(menu, OM_ADDMEMBER, search);

    strip = MenustripObject,
        End;
    if (strip == NULL)
    {
        MUI_DisposeObject(menu);
        return;
    }
    DoMethod(strip, OM_ADDMEMBER, menu);

    project->contextMenu = strip;
    set(project->tree, MUIA_ContextMenu, strip);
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
 * Knoten in den Baum einfuegen (user 0 = kein Eintrag). Der String-
 * Konstruktor/-Destruktor des Baums behandelt User als Zeiger (Totalabsturz
 * beim Einfuegen und Beenden), deshalb bekommt der Baum immer 0; der Knoten
 * wird ueber project->nodes dem Eintrag zugeordnet.
 */
static APTR InsertNode(struct AvibeProject *project, CONST_STRPTR name,
                       APTR parent, APTR prev, ULONG flags)
{
    /* prev: voriges Geschwister (hinter dem eingefuegt wird), NULL = ans Ende.
       Nach einem leeren Ordner-Knoten wuerde "Tail" sonst unter diesem landen. */
    return (APTR)DoMethod(project->tree, MUIM_NListtree_Insert, name, 0,
                          (ULONG)parent,
                          prev != NULL ? (ULONG)prev : AVIBE_NLISTTREE_PREV_TAIL,
                          flags);
}

/*
 * TRUE, wenn der Ordner nichts Anzeigbares enthaelt. Leere Ordner werden als
 * Blatt (ohne TNF_LIST) eingefuegt: NListtree zeichnet den Eintrag nach einem
 * leeren Listenknoten sonst eingerueckt (Struktur im Baum ist richtig).
 */
static BOOL FolderIsEmpty(CONST_STRPTR folder)
{
    APTR context;
    struct ExamineData *data;
    BOOL empty = TRUE;

    context = ObtainDirContextTags(EX_StringNameInput, folder,
                                   EX_DataFields, EXF_NAME | EXF_TYPE,
                                   TAG_DONE);
    if (context == NULL)
        return FALSE;
    while (empty && (data = ExamineDir(context)) != NULL)
    {
        if (AvibeProjectSkipName(data->Name))
            continue;
        if (EXD_IS_DIRECTORY(data) || EXD_IS_FILE(data))
            empty = FALSE;
    }
    ReleaseDirContext(context);
    return empty;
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
    APTR prevNode = NULL;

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
        BOOL hasChildren;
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
        hasChildren = items[i].isDir && !FolderIsEmpty(full);
        node = InsertNode(project, shown, parent, prevNode,
                          hasChildren ? TNF_LIST : 0);
        AvibeLogEvent("PROJEKT: Insert nach, Knoten", (ULONG)node);
        if (node == NULL)
            break;
        project->nodes[user - 1] = node;
        prevNode = node;

#ifdef AVIBE_DEV
        /* Diagnose: Elternknoten, den der Baum wirklich vergeben hat. */
        {
            APTR realParent = (APTR)DoMethod(project->tree,
                MUIM_NListtree_GetEntry, node,
                MUIV_NListtree_GetEntry_Position_Parent, 0);

            AvibeLogEvent("BAUM: Eintrag", user);
            AvibeLogEvent("BAUM: erwarteter Eltern-Knoten", (ULONG)parent);
            AvibeLogEvent("BAUM: echter Eltern-Knoten", (ULONG)realParent);
        }
#endif

        if (hasChildren && depth < AVIBE_PROJECT_MAX_DEPTH)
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
    root = InsertNode(project, title, NULL, NULL,
                      TNF_LIST | TNF_OPEN);
    AvibeLogEvent("PROJEKT: Wurzel eingefuegt, Knoten", (ULONG)root);
    if (root != NULL)
    {
        ScanFolder(project, project->dir, root, 1);
        if (project->truncated)
            InsertNode(project, MSG(MSG_LIST_TRUNCATED_2), root, NULL, 0);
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
    AvibeRecentAddProject(project->dir);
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

BOOL AvibeProjectSetInfo(struct AvibeProject *project,
                         const struct AvibeProjectInfo *edited)
{
    struct AvibeProjectInfo wanted;
    char path[AVIBE_PROJECT_PATHLEN];
    char text[AVIBE_PROJECT_INFOTEXT];
    LONG dosError = 0;

    if (project->dir[0] == '\0')
        return TRUE;

    wanted = project->info;     /* type, target, cflags, ldflags bleiben */
    AvibeProjectCleanText(wanted.name, sizeof(wanted.name), edited->name);
    AvibeProjectCleanText(wanted.make, sizeof(wanted.make), edited->make);
    AvibeProjectCleanText(wanted.compiler, sizeof(wanted.compiler),
                          edited->compiler);
    AvibeProjectCleanText(wanted.stdflags, sizeof(wanted.stdflags),
                          edited->stdflags);

    if (strcmp(wanted.name, project->info.name) == 0 &&
        strcmp(wanted.make, project->info.make) == 0 &&
        strcmp(wanted.compiler, project->info.compiler) == 0 &&
        strcmp(wanted.stdflags, project->info.stdflags) == 0)
        return TRUE;

    /* Ohne Projektdatei und ohne Angaben gibt es nichts zu schreiben. */
    if (!project->haveFile && wanted.name[0] == '\0' &&
        wanted.make[0] == '\0' && wanted.compiler[0] == '\0' &&
        wanted.stdflags[0] == '\0')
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

BOOL AvibeProjectSetFullInfo(struct AvibeProject *project,
                             const struct AvibeProjectInfo *edited)
{
    struct AvibeProjectInfo wanted;
    char path[AVIBE_PROJECT_PATHLEN];
    char text[AVIBE_PROJECT_INFOTEXT];
    LONG dosError = 0;

    if (project->dir[0] == '\0')
        return TRUE;

    wanted = project->info;     /* type, include und exclude bleiben */
    AvibeProjectCleanText(wanted.name, sizeof(wanted.name), edited->name);
    AvibeProjectCleanText(wanted.make, sizeof(wanted.make), edited->make);
    AvibeProjectCleanText(wanted.target, sizeof(wanted.target), edited->target);
    AvibeProjectCleanText(wanted.compiler, sizeof(wanted.compiler),
                          edited->compiler);
    AvibeProjectCleanText(wanted.stdflags, sizeof(wanted.stdflags),
                          edited->stdflags);
    AvibeProjectCleanText(wanted.cflags, sizeof(wanted.cflags), edited->cflags);
    AvibeProjectCleanText(wanted.ldflags, sizeof(wanted.ldflags),
                          edited->ldflags);

    if (!AvibeProjectJoinPath(path, sizeof(path), project->dir,
                              AVIBE_PROJECT_FILE))
        return FALSE;

    AvibeProjectInfoFormat(&wanted, text, sizeof(text));
    if (!AvibeFileWrite(path, text, &dosError))
        return FALSE;

    project->info = wanted;
    project->haveFile = TRUE;
    AvibeProjectRefresh(project);
    return TRUE;
}

/*
 * Makefile aus den Quelldateien in <dir>/src neu schreiben (nur fuer vom
 * Assistenten angelegte Projekte). Ein fehlendes oder von diesem Assistenten
 * erzeugtes Makefile wird geschrieben; ein von Hand gepflegtes bleibt, wie es
 * ist (TRUE, nichts getan).
 */
#define AVIBE_MAKE_MAX_SOURCES  200
#define AVIBE_MAKE_SOURCELEN    72      /* "src/" + Dateiname */
#define AVIBE_MAKE_TEXTLEN      65536

static int CompareSourceNames(const void *first, const void *second)
{
    return strcmp((const char *)first, (const char *)second);
}

BOOL AvibeImportScanAlloc(struct AvibeImportScan *scan)
{
    memset(scan, 0, sizeof(*scan));
    scan->sources = (char (*)[AVIBE_IMPORT_PATHLEN])AllocVecTags(
        AVIBE_IMPORT_MAX_SOURCES * AVIBE_IMPORT_PATHLEN,
        AVT_Type, MEMF_PRIVATE, AVT_ClearWithValue, 0, TAG_DONE);
    scan->incDirs = (char (*)[AVIBE_IMPORT_PATHLEN])AllocVecTags(
        AVIBE_IMPORT_MAX_DIRS * AVIBE_IMPORT_PATHLEN,
        AVT_Type, MEMF_PRIVATE, AVT_ClearWithValue, 0, TAG_DONE);
    if (scan->sources == NULL || scan->incDirs == NULL)
    {
        AvibeImportScanFree(scan);
        return FALSE;
    }
    return TRUE;
}

void AvibeImportScanFree(struct AvibeImportScan *scan)
{
    if (scan->sources != NULL)
        FreeVec(scan->sources);
    if (scan->incDirs != NULL)
        FreeVec(scan->incDirs);
    scan->sources = NULL;
    scan->incDirs = NULL;
}

static void ScanImportFolder(CONST_STRPTR root, CONST_STRPTR relative,
                             ULONG depth, struct AvibeImportScan *scan)
{
    char folder[AVIBE_PROJECT_PATHLEN];
    char item[AVIBE_IMPORT_PATHLEN + 80];
    APTR context;
    struct ExamineData *data;
    BOOL hasHeader = FALSE;

    if (relative[0] == '\0')
        snprintf(folder, sizeof(folder), "%s", root);
    else if (!AvibeProjectJoinPath(folder, sizeof(folder), root, relative))
        return;

    context = ObtainDirContextTags(EX_StringNameInput, folder,
                                   EX_DataFields, EXF_NAME | EXF_TYPE,
                                   TAG_DONE);
    if (context == NULL)
        return;

    while ((data = ExamineDir(context)) != NULL)
    {
        const char *name = data->Name;

        if (name[0] == '.' || AvibeProjectSkipName(name))
            continue;
        if (relative[0] == '\0')
            snprintf(item, sizeof(item), "%s", name);
        else
            snprintf(item, sizeof(item), "%s/%s", relative, name);
        if (scan->exclude != NULL && AvibeProjectIsExcluded(item, scan->exclude))
        {
            scan->excluded++;
            continue;
        }

        if (EXD_IS_DIRECTORY(data))
        {
            if (depth + 1 > AVIBE_IMPORT_MAX_DEPTH)
                scan->truncated = TRUE;
            else if (!AvibeGenSafeMakePath(item) ||
                     strlen(item) >= AVIBE_IMPORT_PATHLEN)
                scan->skipped++;
            else if (scan->collectSuggest &&
                     AvibeProjectIsExcludeCandidate(name))
            {
                ULONG used = (ULONG)strlen(scan->suggest);

                if (used + strlen(item) + 2 < sizeof(scan->suggest))
                    snprintf(scan->suggest + used, sizeof(scan->suggest) - used,
                             "%s%s", used > 0 ? "," : "", item);
            }
            else
                ScanImportFolder(root, item, depth + 1, scan);
        }
        else if (EXD_IS_FILE(data))
        {
            if (AvibeGenIsHeader(name))
                hasHeader = TRUE;
            else if (AvibeGenIsCSource(name))
            {
                if (!AvibeGenSafeMakePath(item) ||
                    strlen(item) >= AVIBE_IMPORT_PATHLEN)
                    scan->skipped++;
                else if (scan->sourceCount >= AVIBE_IMPORT_MAX_SOURCES)
                    scan->truncated = TRUE;
                else
                    snprintf(scan->sources[scan->sourceCount++],
                             AVIBE_IMPORT_PATHLEN, "%s", item);
            }
        }
    }
    ReleaseDirContext(context);

    if (hasHeader)
    {
        if (scan->incCount >= AVIBE_IMPORT_MAX_DIRS)
            scan->truncated = TRUE;
        else
            snprintf(scan->incDirs[scan->incCount++], AVIBE_IMPORT_PATHLEN,
                     "%s", relative[0] == '\0' ? "." : relative);
    }
}

void AvibeProjectScanImport(CONST_STRPTR dir, CONST_STRPTR exclude,
                            struct AvibeImportScan *scan)
{
    scan->exclude = exclude;
    scan->excluded = 0;
    scan->suggest[0] = '\0';
    scan->sourceCount = 0;
    scan->incCount = 0;
    scan->skipped = 0;
    scan->truncated = FALSE;
    ScanImportFolder(dir, "", 0, scan);
    if (scan->sourceCount > 1)
        qsort(scan->sources, scan->sourceCount, AVIBE_IMPORT_PATHLEN,
              CompareSourceNames);
    if (scan->incCount > 1)
        qsort(scan->incDirs, scan->incCount, AVIBE_IMPORT_PATHLEN,
              CompareSourceNames);
}

/* include= aus Avibe.project: zusaetzliche Include-Ordner (auch aus
   ausgelassenen Ordnern), ohne Doppelte. */
static void AddExtraIncludes(struct AvibeImportScan *scan, const char *list)
{
    char entries[16][AVIBE_IMPORT_PATHLEN];
    ULONG n = AvibeProjectSplitList(list, &entries[0][0],
                                    AVIBE_IMPORT_PATHLEN, 16);
    ULONG i, k;

    for (i = 0; i < n; i++)
    {
        BOOL known = FALSE;

        if (!AvibeGenSafeMakePath(entries[i]))
            continue;
        for (k = 0; k < scan->incCount; k++)
            if (strcmp(scan->incDirs[k], entries[i]) == 0)
                known = TRUE;
        if (known || scan->incCount >= AVIBE_IMPORT_MAX_DIRS)
            continue;
        {
            ULONG length = (ULONG)strlen(entries[i]);   /* < AVIBE_IMPORT_PATHLEN */

            memcpy(scan->incDirs[scan->incCount], entries[i], length + 1);
            scan->incCount++;
        }
    }
}

/* Makefile eines importierten Ordners: alle *.c rekursiv. */
static BOOL WriteImportMakefile(CONST_STRPTR path, CONST_STRPTR dir,
                                const struct AvibeProjectInfo *info)
{
    struct AvibeImportScan scan;
    const char **sources = NULL, **incDirs = NULL;
    char *text = NULL;
    ULONG i, length;
    LONG dosError = 0;
    BOOL ok = FALSE;

    if (!AvibeImportScanAlloc(&scan))
        return FALSE;
    sources = (const char **)AllocVecTags(
        AVIBE_IMPORT_MAX_SOURCES * sizeof(char *), AVT_Type, MEMF_PRIVATE,
        TAG_DONE);
    incDirs = (const char **)AllocVecTags(
        AVIBE_IMPORT_MAX_DIRS * sizeof(char *), AVT_Type, MEMF_PRIVATE,
        TAG_DONE);
    text = (char *)AllocVecTags(AVIBE_MAKE_TEXTLEN, AVT_Type, MEMF_PRIVATE,
                                TAG_DONE);
    if (sources == NULL || incDirs == NULL || text == NULL)
        goto done;

    AvibeProjectScanImport(dir, info->exclude, &scan);
    AddExtraIncludes(&scan, info->include);
    for (i = 0; i < scan.sourceCount; i++)
        sources[i] = scan.sources[i];
    for (i = 0; i < scan.incCount; i++)
        incDirs[i] = scan.incDirs[i];

    length = AvibeGenMakefileEx(info, AvibePrefsToolchain(), sources,
                                scan.sourceCount, incDirs, scan.incCount,
                                text, AVIBE_MAKE_TEXTLEN);
    if (length != 0)
        ok = AvibeFileWrite(path, text, &dosError);

done:
    if (text != NULL)
        FreeVec(text);
    if (sources != NULL)
        FreeVec(sources);
    if (incDirs != NULL)
        FreeVec(incDirs);
    AvibeImportScanFree(&scan);
    return ok;
}

BOOL AvibeProjectWriteMakefile(CONST_STRPTR dir,
                               const struct AvibeProjectInfo *info)
{
    char path[AVIBE_PROJECT_PATHLEN];
    char srcDir[AVIBE_PROJECT_PATHLEN];
    char (*names)[AVIBE_MAKE_SOURCELEN];
    const char **list;
    char *text;
    APTR context;
    struct ExamineData *data;
    ULONG count = 0, length, i;
    BOOL ok = FALSE;
    LONG dosError = 0;

    if (!AvibeProjectJoinPath(path, sizeof(path), dir, AVIBE_GEN_MAKEFILE) ||
        !AvibeProjectJoinPath(srcDir, sizeof(srcDir), dir, "src"))
        return FALSE;

    if (AvibeFileExists(path))
    {
        STRPTR old = NULL;
        ULONG oldLength = 0;
        BOOL ours = FALSE;

        if (AvibeFileRead(path, &old, &oldLength, &dosError))
        {
            ours = AvibeGenIsGeneratedMakefile(old, oldLength);
            AvibeFileFree(old);
        }
        if (!ours)
            return TRUE;        /* von Hand gepflegt: nicht anfassen */
    }

    if (strcmp(info->type, AVIBE_TYPE_IMPORT) == 0)
        return WriteImportMakefile(path, dir, info);

    names = (char (*)[AVIBE_MAKE_SOURCELEN])AllocVecTags(
        AVIBE_MAKE_MAX_SOURCES * AVIBE_MAKE_SOURCELEN,
        AVT_Type, MEMF_PRIVATE, AVT_ClearWithValue, 0, TAG_DONE);
    list = (const char **)AllocVecTags(
        AVIBE_MAKE_MAX_SOURCES * sizeof(char *),
        AVT_Type, MEMF_PRIVATE, AVT_ClearWithValue, 0, TAG_DONE);
    text = (char *)AllocVecTags(AVIBE_MAKE_TEXTLEN, AVT_Type, MEMF_PRIVATE,
                                TAG_DONE);
    if (names == NULL || list == NULL || text == NULL)
        goto done;

    context = ObtainDirContextTags(EX_StringNameInput, srcDir,
                                   EX_DataFields, EXF_NAME | EXF_TYPE,
                                   TAG_DONE);
    if (context != NULL)
    {
        while ((data = ExamineDir(context)) != NULL &&
               count < AVIBE_MAKE_MAX_SOURCES)
        {
            ULONG nameLength = (ULONG)strlen(data->Name);

            if (!EXD_IS_FILE(data) || nameLength < 3 || nameLength > 60 ||
                strcmp(data->Name + nameLength - 2, ".c") != 0)
                continue;
            snprintf(names[count], AVIBE_MAKE_SOURCELEN, "src/%s",
                     data->Name);
            count++;
        }
        ReleaseDirContext(context);
    }

    if (count > 1)
        qsort(names, count, AVIBE_MAKE_SOURCELEN, CompareSourceNames);
    for (i = 0; i < count; i++)
        list[i] = names[i];

    length = AvibeGenMakefile(info, AvibePrefsToolchain(), list, count, text,
                              AVIBE_MAKE_TEXTLEN);
    if (length == 0)
        goto done;
    ok = AvibeFileWrite(path, text, &dosError);

done:
    if (text != NULL)
        FreeVec(text);
    if (list != NULL)
        FreeVec(list);
    if (names != NULL)
        FreeVec(names);
    return ok;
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

BOOL AvibeProjectActiveEntry(struct AvibeProject *project, char *path,
                             ULONG size, BOOL *isDir)
{
    ULONG node = 0;
    ULONG index;

    if (project->dir[0] == '\0')
        return FALSE;
    GetAttr(MUIA_NListtree_Active, project->tree, &node);
    if (node == 0 || (LONG)node < 0)
        return FALSE;
    for (index = 0; index < project->count; index++)
        if (project->nodes[index] == (APTR)node)
            break;
    if (index >= project->count)
        return FALSE;
    snprintf(path, size, "%s", project->paths[index]);
    if (isDir != NULL)
        *isDir = project->isDir[index];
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
        AvibeUiShowMessage(app, window, MSG(MSG_OPEN_PROJECT_2),
                           MSG(MSG_THE_FILE_REQUESTER_COULD_NOT));
        return FALSE;
    }

    if (MUI_AslRequestTags(requester,
            ASLFR_Window, rawWindow,
            ASLFR_SleepWindow, TRUE,
            ASLFR_TitleText, MSG(MSG_CHOOSE_PROJECT_FOLDER),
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
    if (project->contextMenu != NULL)
    {
        /* Der Baum ist mit dem Fenster schon weg. */
        MUI_DisposeObject(project->contextMenu);
        project->contextMenu = NULL;
    }
}

BOOL AvibeProjectFileExists(CONST_STRPTR path)
{
    BPTR lock = Lock(path, SHARED_LOCK);

    if (lock == ZERO)
        return FALSE;
    UnLock(lock);
    return TRUE;
}
