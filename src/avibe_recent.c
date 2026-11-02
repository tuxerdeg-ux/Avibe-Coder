/*
 * Zuletzt geoeffnete Dateien und Projekte (siehe avibe_recent.h).
 */

#ifndef AVIBE_RECENT_HOST_TEST
#define __USE_INLINE__
#include <exec/types.h>
#include <libraries/mui.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include "avibe_locale.h"
#include "avibe_msg.h"
#endif

#include <stdio.h>
#include <string.h>

#include "avibe_recent.h"

static char recentFiles[AVIBE_RECENT_MAX][AVIBE_RECENT_PATHLEN];
static char recentProjects[AVIBE_RECENT_MAX][AVIBE_RECENT_PATHLEN];
static BOOL recentDirty = TRUE;

void AvibeRecentInsert(char list[][AVIBE_RECENT_PATHLEN], ULONG max,
                       CONST_STRPTR path)
{
    ULONG i, found = max - 1;

    if (path == NULL || path[0] == '\0' || strlen(path) >= AVIBE_RECENT_PATHLEN)
        return;

    for (i = 0; i < max; i++)
    {
        if (strcmp(list[i], path) == 0)
        {
            found = i;
            break;
        }
    }
    /* Eintraege vor der Fundstelle (oder alle, wenn neu) nach hinten schieben. */
    for (i = found; i > 0; i--)
        memcpy(list[i], list[i - 1], AVIBE_RECENT_PATHLEN);
    snprintf(list[0], AVIBE_RECENT_PATHLEN, "%s", path);
}

void AvibeRecentTitle(char *out, ULONG size, CONST_STRPTR path, ULONG maxChars)
{
    ULONG length = (ULONG)strlen(path);

    if (size == 0)
        return;
    if (maxChars + 1 > size)
        maxChars = size - 1;
    if (length <= maxChars || maxChars < 8)
        snprintf(out, size, "%s", path);
    else
        snprintf(out, size, "...%s", path + length - (maxChars - 3));
}

static void Save(void)
{
#ifndef AVIBE_RECENT_HOST_TEST
    FILE *file = fopen(AVIBE_RECENT_FILE_ID, "w");
    ULONG i;

    if (file == NULL)
        return;
    for (i = 0; i < AVIBE_RECENT_MAX; i++)
        if (recentFiles[i][0] != '\0')
            fprintf(file, "F|%s\n", recentFiles[i]);
    for (i = 0; i < AVIBE_RECENT_MAX; i++)
        if (recentProjects[i][0] != '\0')
            fprintf(file, "P|%s\n", recentProjects[i]);
    fclose(file);
#endif
}

void AvibeRecentLoad(void)
{
#ifndef AVIBE_RECENT_HOST_TEST
    FILE *file = fopen(AVIBE_RECENT_FILE_ID, "r");
    char line[AVIBE_RECENT_PATHLEN + 4];
    ULONG nf = 0, np = 0;

    memset(recentFiles, 0, sizeof(recentFiles));
    memset(recentProjects, 0, sizeof(recentProjects));
    recentDirty = TRUE;
    if (file == NULL)
        return;

    /* Datei steht neueste zuerst: in dieser Reihenfolge uebernehmen. */
    while (fgets(line, sizeof(line), file) != NULL)
    {
        size_t n = strlen(line);

        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r'))
            line[--n] = '\0';
        if (n < 3 || line[1] != '|')
            continue;
        if (line[0] == 'F' && nf < AVIBE_RECENT_MAX)
            snprintf(recentFiles[nf++], AVIBE_RECENT_PATHLEN, "%.*s", AVIBE_RECENT_PATHLEN - 1, line + 2);
        else if (line[0] == 'P' && np < AVIBE_RECENT_MAX)
            snprintf(recentProjects[np++], AVIBE_RECENT_PATHLEN, "%.*s", AVIBE_RECENT_PATHLEN - 1, line + 2);
    }
    fclose(file);
#endif
}

void AvibeRecentAddFile(CONST_STRPTR path)
{
    AvibeRecentInsert(recentFiles, AVIBE_RECENT_MAX, path);
    recentDirty = TRUE;
    Save();
}

void AvibeRecentAddProject(CONST_STRPTR dir)
{
    AvibeRecentInsert(recentProjects, AVIBE_RECENT_MAX, dir);
    recentDirty = TRUE;
    Save();
}

CONST_STRPTR AvibeRecentFile(ULONG n)
{
    return (n < AVIBE_RECENT_MAX && recentFiles[n][0] != '\0') ? recentFiles[n] : NULL;
}

CONST_STRPTR AvibeRecentProject(ULONG n)
{
    return (n < AVIBE_RECENT_MAX && recentProjects[n][0] != '\0') ? recentProjects[n] : NULL;
}

#ifndef AVIBE_RECENT_HOST_TEST

#define TITLE_CHARS 70

static char itemTitles[2][AVIBE_RECENT_MAX][TITLE_CHARS + 8];

Object *AvibeRecentCreateItem(BOOL project, ULONG n)
{
    char *title = itemTitles[project ? 1 : 0][n];

    snprintf(title, sizeof(itemTitles[0][0]), "%s", MSG(MSG_RECENT_NONE));
    return MenuitemObject,
        MUIA_Menuitem_Title, title,
        MUIA_Menuitem_Enabled, FALSE,
        MUIA_UserData, (project ? AVIBE_MENU_RECENT_PROJECT : AVIBE_MENU_RECENT_FILE) + n,
    End;
}

void AvibeRecentRefreshMenu(Object *menustrip)
{
    ULONG kind, n;

    if (!recentDirty || menustrip == NULL)
        return;
    recentDirty = FALSE;

    for (kind = 0; kind < 2; kind++)
    {
        for (n = 0; n < AVIBE_RECENT_MAX; n++)
        {
            ULONG id = (kind ? AVIBE_MENU_RECENT_PROJECT : AVIBE_MENU_RECENT_FILE) + n;
            Object *item = (Object *)DoMethod(menustrip, MUIM_FindUData, id);
            CONST_STRPTR path = kind ? AvibeRecentProject(n) : AvibeRecentFile(n);
            char *title = itemTitles[kind][n];

            if (item == NULL)
                continue;
            if (path != NULL)
                AvibeRecentTitle(title, sizeof(itemTitles[0][0]), path, TITLE_CHARS);
            else
                snprintf(title, sizeof(itemTitles[0][0]), "%s", MSG(MSG_RECENT_NONE));
            set(item, MUIA_Menuitem_Title, (ULONG)title);
            set(item, MUIA_Menuitem_Enabled, path != NULL ? TRUE : FALSE);
        }
    }
}

#endif
