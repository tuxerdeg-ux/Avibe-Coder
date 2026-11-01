#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>
#include <mui/NListtree_mcc.h>
#include <mui/NListview_mcc.h>
#include <mui/Aboutbox_mcc.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include "avibe_windows.h"
#include "avibe_editor.h"
#include "avibe_shell.h"
#include "avibe_findall.h"
#include "avibe_symlist.h"
#include "avibe_project.h"
#include "avibe_build.h"
#include "avibe_ui_state.h"
#include "avibe_locale.h"
#include "avibe_msg.h"

Object *AvibeCreateEditorLayout(Object **tabsGroupOut, Object **pageGroupOut,
                                Object **statusTextOut, struct AvibeShell *shell,
                                struct AvibeFindAll *findAll,
                                struct AvibeSymList *symList,
                                struct AvibeProject *project,
                                struct AvibeBuild *build,
                                Object *toolbar)
{
    static STRPTR rightTabs[4];
    static STRPTR bottomTabs[6];

    rightTabs[0] = (STRPTR)MSG(MSG_FN);
    rightTabs[1] = (STRPTR)MSG(MSG_STR);
    rightTabs[2] = (STRPTR)MSG(MSG_SYM);
    rightTabs[3] = NULL;

    bottomTabs[0] = (STRPTR)MSG(MSG_INFO);
    bottomTabs[1] = (STRPTR)MSG(MSG_OUTPUT);
    bottomTabs[2] = (STRPTR)MSG(MSG_DEBUGGING_INFO);
    bottomTabs[3] = (STRPTR)MSG(MSG_TERMINAL_SHELL);
    bottomTabs[4] = (STRPTR)MSG(MSG_BUILD_2);
    bottomTabs[5] = NULL;

    Object *layout;
    Object *statusText = NULL;
    Object *statusLamp = NULL;
    Object *projectTree = NULL;
    Object *projectTreeView = NULL;
    Object *tabsGroup = NULL;
    Object *pageGroup = NULL;
    Object *rightPages = NULL;
    Object *bottomPages = NULL;
    Object *shellLayout;
    Object *resultsLayout;
    Object *buildLayout;
    Object *diagLayout;

    if (tabsGroupOut != NULL)
        *tabsGroupOut = NULL;
    if (pageGroupOut != NULL)
        *pageGroupOut = NULL;
    if (statusTextOut != NULL)
        *statusTextOut = NULL;

    /* Shell fuer den Reiter "Terminal (Shell)". */
    shellLayout = AvibeShellCreateLayout(shell);
    if (shellLayout == NULL)
        return NULL;

    /* Reiter "Build": Ausgabe von make mit anklickbaren Fehlern. */
    buildLayout = AvibeBuildCreateLayout(build);
    if (buildLayout == NULL)
        return NULL;
    diagLayout = AvibeBuildCreateDiagLayout(build);
    if (diagLayout == NULL)
        return NULL;

    /* Trefferliste von "Suchen in Dateien" fuer den Reiter "Ausgaben". */
    resultsLayout = AvibeFindAllCreateResults(findAll);
    if (resultsLayout == NULL)
        return NULL;

    /* Vor dem Layout anlegen: die Reihenfolge der Tags ist nicht festgelegt. */
    statusLamp = AvibeUiCreateStatusLamp();

    if (toolbar == NULL)
        return NULL;

    layout = VGroup,
        /* Werkzeugleiste ganz oben */
        Child, toolbar,

        Child, HGroup,

            /* Linke Seitenleiste: Projekt und Dateien */
            Child, VGroup,
                Child, projectTreeView = NListviewObject,
                    MUIA_NListview_NList, projectTree = NListtreeObject,
                        /* Namen werden vom Baum kopiert und wieder freigegeben. */
                        MUIA_NListtree_ConstructHook,
                        MUIV_NListtree_ConstructHook_String,
                        MUIA_NListtree_DestructHook,
                        MUIV_NListtree_DestructHook_String,
                        /* Doppelklick auf Ordner und Dateien melden. */
                        MUIA_NListtree_DoubleClick,
                        MUIV_NListtree_DoubleClick_All,
                        MUIA_NListtree_TreeColumn, 0,
                        MUIA_NListtree_Title, FALSE,
                        MUIA_NListtree_EmptyNodes, TRUE,
                        MUIA_NListtree_MultiSelect,
                        MUIV_NListtree_MultiSelect_None,
                    End,
                    MUIA_Weight, 100,
                End,
                MUIA_Weight, 15,
                MUIA_VertWeight, 100,
            End,

            /* Teiler: Breite von Projektbaum und Editor per Maus aendern */
            Child, BalanceObject, End,

            /* Mitte: Editor oben, Ausgabe unten */
            Child, VGroup,

                Child, VGroup,

                    /* Reiterleiste: ein Reiter pro offenem Dokument; die
                       Reiter werden zur Laufzeit eingefuegt. */
                    Child, ScrollgroupObject,
                        MUIA_VertWeight, 0,
                        MUIA_Scrollgroup_FreeHoriz, TRUE,
                        MUIA_Scrollgroup_FreeVert, FALSE,
                        MUIA_Scrollgroup_AutoBars, TRUE,
                        MUIA_Scrollgroup_Contents, VirtgroupObject,
                            MUIA_Group_Horiz, TRUE,
                            MUIA_Group_Spacing, 0,
                            Child, tabsGroup = HGroup,
                                MUIA_Group_Spacing, 2,
                                MUIA_HorizWeight, 0,
                            End,
                            Child, RectangleObject,
                                MUIA_HorizWeight, 1000,
                            End,
                        End,
                    End,

                    /* Seitenwechsler: ein Editor pro Dokument. */
                    Child, pageGroup = GroupObject,
                        MUIA_Group_PageMode, TRUE,
                    End,
                    MUIA_HorizWeight, 100,
                    MUIA_VertWeight, 75,
                End,

                /* Teiler: Hoehe von Editor und Ausgabe */
                Child, BalanceObject, End,

                Child, VGroup,
                    Child, bottomPages = RegisterGroup(bottomTabs),
                        Child, VGroup,
                            Child, TextObject,
                                MUIA_Text_Contents, MSG(MSG_READY),
                            End,
                            Child, RectangleObject,
                                MUIA_Weight, 100,
                            End,
                        End,
                        Child, resultsLayout,
                        Child, diagLayout,
                        Child, shellLayout,
                        Child, buildLayout,
                        MUIA_Weight, 100,
                    End,
                    MUIA_HorizWeight, 100,
                    MUIA_VertWeight, 25,
                End,

                MUIA_Weight, 70,
                MUIA_VertWeight, 100,
            End,

            /* Teiler: Breite von Editor und Informationen */
            Child, BalanceObject, End,

            /* Rechte Seitenleiste: Informationen */
            Child, VGroup,
                Child, rightPages = RegisterGroup(rightTabs),
                    Child, symList->views[0],
                    Child, symList->views[1],
                    Child, symList->views[2],
                    MUIA_Weight, 100,
                End,
                Child, symList->summaryText,
                MUIA_Weight, 15,
                MUIA_VertWeight, 100,
            End,
        End,
        MUIA_Weight, 100,

        /* Statusanzeige bleibt unterhalb der gesamten Aufteilung */
        Child, HGroup,
            MUIA_Group_Spacing, 4,
            MUIA_Weight, 0,
            Child, statusLamp,
            Child, statusText = TextObject,
                MUIA_Text_Contents,
                AvibeUiInitialStatusText(),
                MUIA_Weight, 100,
            End,
        End,
    End;

    if (layout == NULL || projectTree == NULL || projectTreeView == NULL ||
        tabsGroup == NULL || pageGroup == NULL || rightPages == NULL ||
        bottomPages == NULL || statusText == NULL)
        return NULL;

    findAll->bottomPages = bottomPages;
    project->tree = projectTree;
    project->treeView = projectTreeView;

    if (tabsGroupOut != NULL)
        *tabsGroupOut = tabsGroup;
    if (pageGroupOut != NULL)
        *pageGroupOut = pageGroup;
    if (statusTextOut != NULL)
        *statusTextOut = statusText;

    return layout;
}

/*
 * Hauptfenster: Anfangsgroesse = ganzer Bildschirm (MUI begrenzt auf den
 * sichtbaren Bereich). AvibeFitWindowToScreen() rundet das nach dem Oeffnen
 * auf die tatsaechliche Flaeche unter der Titelleiste ab.
 */
Object *AvibeCreateEditorWindow(Object *layout)
{
    if (layout == NULL)
        return NULL;

    if (AVIBE_WINDOW_PUBLIC_SCREEN != NULL)
    {
        return WindowObject,
            MUIA_Window_Title, AVIBE_WINDOW_TITLE,
            MUIA_Window_AppWindow, TRUE,
            MUIA_Window_PublicScreen, AVIBE_WINDOW_PUBLIC_SCREEN,
            MUIA_Window_LeftEdge, MUIV_Window_LeftEdge_Centered,
            MUIA_Window_TopEdge, MUIV_Window_TopEdge_Centered,
            MUIA_Window_Width, MUIV_Window_Width_Screen(100),
            MUIA_Window_Height, MUIV_Window_Height_Screen(100),
            WindowContents, layout,
        End;
    }

    return WindowObject,
        MUIA_Window_Title, AVIBE_WINDOW_TITLE,
        MUIA_Window_AppWindow, TRUE,
        MUIA_Window_LeftEdge, MUIV_Window_LeftEdge_Centered,
        MUIA_Window_TopEdge, MUIV_Window_TopEdge_Centered,
        MUIA_Window_Width, MUIV_Window_Width_Screen(100),
        MUIA_Window_Height, MUIV_Window_Height_Screen(100),
        WindowContents, layout,
    End;
}

/*
 * Offenes Hauptfenster an den Bildschirm anpassen. maximize: das Fenster
 * bekommt die ganze Flaeche unter der Bildschirm-Titelleiste (Standard);
 * sonst wird nur zurechtgerueckt, was ueber den Rand hinausragt (gemerkte
 * Position nach einem Wechsel der Bildschirmgroesse).
 */
void AvibeFitWindowToScreen(Object *windowObject, BOOL maximize)
{
    struct Window *win = NULL;
    struct Screen *scr;
    LONG left, top, width, height, areaTop, areaHeight;

    if (windowObject == NULL ||
        !GetAttr(MUIA_Window_Window, windowObject, (ULONG *)&win) || win == NULL)
        return;

    scr = win->WScreen;
    if (scr == NULL)
        return;

    areaTop = scr->BarHeight + 1;
    areaHeight = scr->Height - areaTop;
    left = win->LeftEdge;
    top = win->TopEdge;
    width = win->Width;
    height = win->Height;

    if (maximize)
    {
        left = 0;
        top = areaTop;
        width = scr->Width;
        height = areaHeight;
    }
    else
    {
        if (width > scr->Width)
            width = scr->Width;
        if (height > areaHeight)
            height = areaHeight;
        if (left < 0)
            left = 0;
        if (top < areaTop)
            top = areaTop;
        if (left + width > scr->Width)
            left = scr->Width - width;
        if (top + height > scr->Height)
            top = scr->Height - height;
    }

    if (left != win->LeftEdge || top != win->TopEdge ||
        width != win->Width || height != win->Height)
        ChangeWindowBox(win, left, top, width, height);
}

Object *AvibeCreateAboutWindow(void)
{
    /*
     * Aboutbox.mcc liest Name, Version, Autor, Copyright und Beschreibung aus
     * den MUIA_Application_#?-Attributen der Anwendung; das Fenster muss daher
     * erst nach dem Erzeugen der Anwendung per OM_ADDMEMBER angefuegt werden.
     * Format und Zeichensatz (ISO Latin1) siehe MCC_Aboutbox.doc.
     */
    CONST_STRPTR credits =
        MSG(MSG_B_A_N_AVIBEEDITOR_MCC);

    return AboutboxObject,
        MUIA_Aboutbox_Credits, credits,
    End;
}
