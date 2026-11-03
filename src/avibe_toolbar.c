/*
 * avibe_toolbar.c - Werkzeugleiste (TheBar.mcc / TheBarVirt.mcc)
 *
 * Avibe Coder - Copyright (C) 2026 Christian Foltin, alle Rechte vorbehalten
 */
#define __USE_INLINE__

#include <stdio.h>
#include <exec/types.h>
#include <libraries/mui.h>
#include <mui/TheBar_mcc.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include "avibe_toolbar.h"
#include "avibe_toolbar_icons.h"
#include "avibe_menu.h"
#include "avibe_locale.h"
#include "avibe_msg.h"

#define AVIBE_TOOLBAR_MAXBUTTONS 24

/* Schaltflaechen in Gruppen; die ID ist der Menue-Auftrag. */
struct AvibeToolbarItem
{
    ULONG icon;       /* AVIBE_ICON_..., oder MUIV_TheBar_BarSpacer */
    ULONG id;         /* AVIBE_MENU_... */
    ULONG labelId;    /* Text-ID (Beschriftung und Hilfe) */
};

static const struct AvibeToolbarItem Items[] =
{
    { AVIBE_ICON_NEW,         AVIBE_MENU_NEW,         MSG_NEW },
    { AVIBE_ICON_OPEN,        AVIBE_MENU_OPEN,        MSG_OPEN },
    { AVIBE_ICON_SAVE,        AVIBE_MENU_SAVE,        MSG_SAVE },
    { AVIBE_ICON_SAVEALL,     AVIBE_MENU_SAVE_ALL,    MSG_SAVE_ALL },
    { MUIV_TheBar_BarSpacer,  0, 0 },
    { AVIBE_ICON_UNDO,        AVIBE_MENU_UNDO,        MSG_UNDO },
    { AVIBE_ICON_REDO,        AVIBE_MENU_REDO,        MSG_REDO },
    { AVIBE_ICON_CUT,         AVIBE_MENU_CUT,         MSG_CUT },
    { AVIBE_ICON_COPY,        AVIBE_MENU_COPY,        MSG_COPY },
    { AVIBE_ICON_PASTE,       AVIBE_MENU_PASTE,       MSG_PASTE },
    { MUIV_TheBar_BarSpacer,  0, 0 },
    { AVIBE_ICON_FIND,        AVIBE_MENU_FINDALL,     MSG_FIND_AND_REPLACE_2 },
    { AVIBE_ICON_FINDPROJECT, AVIBE_MENU_FINDPROJECT, MSG_SEARCH_IN_PROJECT_2 },
    { MUIV_TheBar_BarSpacer,  0, 0 },
    { AVIBE_ICON_BUILD,       AVIBE_MENU_BUILD,       MSG_BUILD },
    { AVIBE_ICON_RUN,         AVIBE_MENU_RUN,         MSG_RUN },
    { AVIBE_ICON_CLEAN,       AVIBE_MENU_BUILD_CLEAN, MSG_CLEAN },
    { AVIBE_ICON_STOP,        AVIBE_MENU_BUILD_STOP,  MSG_STOP },
};

#define AVIBE_TOOLBAR_ITEMS (sizeof(Items) / sizeof(Items[0]))

/*
 * Bilder: Liegt PROGDIR:Pics/avibe.png neben dem Programm, wird sie benutzt
 * (so lassen sich die Symbole austauschen). Sonst schreibt das Programm den
 * eingebauten Streifen nach T: und loescht ihn beim Beenden wieder.
 */
#define AVIBE_TOOLBAR_TEMPDIR  "T:"
#define AVIBE_TOOLBAR_TEMPNAME "avibe_toolbar.png"

static BOOL TempWritten = FALSE;

static BOOL FileExists(const char *path)
{
    FILE *f = fopen(path, "rb");

    if (f == NULL)
        return FALSE;
    fclose(f);
    return TRUE;
}

static BOOL WriteTempStrip(void)
{
    FILE *f = fopen(AVIBE_TOOLBAR_TEMPDIR AVIBE_TOOLBAR_TEMPNAME, "wb");
    BOOL ok;

    if (f == NULL)
        return FALSE;
    ok = fwrite(AvibeToolbarPng, 1, (size_t)AvibeToolbarPngSize, f) ==
         (size_t)AvibeToolbarPngSize;
    if (fclose(f) != 0)
        ok = FALSE;
    if (!ok)
        remove(AVIBE_TOOLBAR_TEMPDIR AVIBE_TOOLBAR_TEMPNAME);
    return ok;
}

void AvibeToolbarCleanup(void)
{
    if (TempWritten)
    {
        remove(AVIBE_TOOLBAR_TEMPDIR AVIBE_TOOLBAR_TEMPNAME);
        TempWritten = FALSE;
    }
}

/* Wird beim Erzeugen gefuellt; TheBar kopiert die Texte nicht. */
static struct MUIS_TheBar_Button Buttons[AVIBE_TOOLBAR_MAXBUTTONS + 1];

Object *AvibeToolbarCreate(Object **barOut)
{
    Object *bar = NULL;
    Object *group;
    ULONG i;
    const char *drawer = "PROGDIR:Pics";
    const char *strip = AVIBE_ICON_STRIP;

    if (!FileExists("PROGDIR:Pics/" AVIBE_ICON_STRIP) && WriteTempStrip())
    {
        TempWritten = TRUE;
        drawer = AVIBE_TOOLBAR_TEMPDIR;
        strip = AVIBE_TOOLBAR_TEMPNAME;
    }

    if (barOut != NULL)
        *barOut = NULL;

    for (i = 0; i < AVIBE_TOOLBAR_ITEMS; i++)
    {
        struct MUIS_TheBar_Button *b = &Buttons[i];

        b->flags = 0;
        b->exclude = 0;
        b->_class = NULL;
        b->obj = NULL;
        if (Items[i].icon == MUIV_TheBar_BarSpacer)
        {
            b->img = MUIV_TheBar_BarSpacer;
            b->ID = MUIV_TheBar_BarSpacer;
            b->text = NULL;
            b->help = NULL;
        }
        else
        {
            b->img = Items[i].icon;
            b->ID = Items[i].id;
            b->text = (const char *)MSG(Items[i].labelId);
            b->help = (const char *)MSG(Items[i].labelId);
        }
    }
    Buttons[AVIBE_TOOLBAR_ITEMS].img = MUIV_TheBar_End;
    Buttons[AVIBE_TOOLBAR_ITEMS].ID = MUIV_TheBar_End;
    Buttons[AVIBE_TOOLBAR_ITEMS].text = NULL;
    Buttons[AVIBE_TOOLBAR_ITEMS].help = NULL;
    Buttons[AVIBE_TOOLBAR_ITEMS].flags = 0;
    Buttons[AVIBE_TOOLBAR_ITEMS].exclude = 0;
    Buttons[AVIBE_TOOLBAR_ITEMS]._class = NULL;
    Buttons[AVIBE_TOOLBAR_ITEMS].obj = NULL;

    /*
     * TheBarVirt: die Leiste liegt in einer Scrollgroup und bleibt bei
     * schmalem Fenster erreichbar. Die Bilder: ein PNG-Streifen, von TheBar
     * ueber die Datatypes geladen (siehe oben, PROGDIR:Pics oder T:).
     */
    group = ScrollgroupObject,
        MUIA_VertWeight, 0,
        MUIA_Scrollgroup_FreeHoriz, TRUE,
        MUIA_Scrollgroup_FreeVert, FALSE,
        MUIA_Scrollgroup_AutoBars, TRUE,
        MUIA_Scrollgroup_Contents, bar = TheBarVirtObject,
            MUIA_Group_Horiz, TRUE,
            MUIA_TheBar_Buttons, Buttons,
            MUIA_TheBar_PicsDrawer, (ULONG)drawer,
            MUIA_TheBar_Strip, (ULONG)strip,
            MUIA_TheBar_StripCols, AVIBE_ICON_COUNT,
            MUIA_TheBar_StripRows, 1,
            MUIA_TheBar_ViewMode, MUIV_TheBar_ViewMode_Gfx,
            MUIA_TheBar_Borderless, TRUE,
            MUIA_TheBar_Raised, TRUE,
            MUIA_TheBar_Sunny, TRUE,
            MUIA_TheBar_IgnoreAppearance, TRUE,
            MUIA_TheBar_EnableKeys, FALSE,
        End,
    End;

    if (group == NULL || bar == NULL)
    {
        if (group != NULL)
            MUI_DisposeObject(group);
        return NULL;
    }

    if (barOut != NULL)
        *barOut = bar;
    return group;
}

/* Welche Bedingung ein Symbol freigibt (0 = immer): Zustandsbits, alle noetig. */
static ULONG EnableMask(ULONG id, ULONG *forbidden)
{
    *forbidden = 0;
    switch (id)
    {
        case AVIBE_MENU_SAVE:        return AVIBE_TB_SAVE;
        case AVIBE_MENU_SAVE_ALL:    return AVIBE_TB_SAVE_ALL;
        case AVIBE_MENU_UNDO:        return AVIBE_TB_UNDO;
        case AVIBE_MENU_REDO:        return AVIBE_TB_REDO;
        case AVIBE_MENU_CUT:
        case AVIBE_MENU_COPY:        return AVIBE_TB_SELECTION;
        case AVIBE_MENU_FINDPROJECT: return AVIBE_TB_PROJECT;
        case AVIBE_MENU_BUILD:
        case AVIBE_MENU_RUN:
        case AVIBE_MENU_BUILD_CLEAN: *forbidden = AVIBE_TB_RUNNING; return AVIBE_TB_PROJECT;
        case AVIBE_MENU_BUILD_STOP:  return AVIBE_TB_RUNNING;
        default:                     return 0;
    }
}

void AvibeToolbarUpdate(Object *bar, ULONG state)
{
    static ULONG last = 0xFFFFFFFFUL;
    ULONG i;

    if (bar == NULL || state == last)
        return;
    last = state;

    for (i = 0; i < AVIBE_TOOLBAR_ITEMS; i++)
    {
        ULONG forbidden;
        ULONG need;
        BOOL enabled;

        if (Items[i].icon == MUIV_TheBar_BarSpacer)
            continue;
        need = EnableMask(Items[i].id, &forbidden);
        enabled = (state & need) == need && (state & forbidden) == 0;
        IDoMethod(bar, MUIM_TheBar_SetAttr, Items[i].id,
                  MUIV_TheBar_Attr_Disabled, enabled ? FALSE : TRUE);
    }
}

void AvibeToolbarConnect(Object *bar, Object *app)
{
    ULONG i;

    if (bar == NULL || app == NULL)
        return;

    for (i = 0; i < AVIBE_TOOLBAR_ITEMS; i++)
    {
        if (Items[i].icon == MUIV_TheBar_BarSpacer)
            continue;
        /* Tooltip ausdruecklich auf die Schaltflaeche setzen (Bubble Help). */
        {
            Object *button = (Object *)IDoMethod(bar, MUIM_TheBar_GetObject,
                                                  Items[i].id);

            if (button != NULL)
                set(button, MUIA_ShortHelp, (ULONG)MSG(Items[i].labelId));
        }

        /* Wie beim Menue: Klick meldet den Auftrag an die Hauptschleife. */
        IDoMethod(bar, MUIM_TheBar_Notify, Items[i].id, MUIA_Pressed, FALSE,
                 app, 2, MUIM_Application_ReturnID, Items[i].id);
    }
}
