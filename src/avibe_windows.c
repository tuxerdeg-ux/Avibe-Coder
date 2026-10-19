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

Object *AvibeCreateEditorLayout(Object **tabsGroupOut, Object **pageGroupOut,
                                Object **statusTextOut, struct AvibeShell *shell,
                                struct AvibeFindAll *findAll)
{
    static STRPTR rightTabs[] =
    {
        "Fkt",
        "Str",
        "Sym",
        NULL
    };

    static STRPTR bottomTabs[] =
    {
        "Info",
        "Ausgaben",
        "Debugging Infos",
        "Terminal (Shell)",
        NULL
    };

    Object *layout;
    Object *statusText = NULL;
    Object *projectTree = NULL;
    Object *projectTreeView = NULL;
    Object *tabsGroup = NULL;
    Object *pageGroup = NULL;
    Object *rightPages = NULL;
    Object *bottomPages = NULL;
    Object *shellLayout;
    Object *resultsLayout;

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

    /* Trefferliste von "Suchen in Dateien" fuer den Reiter "Ausgaben". */
    resultsLayout = AvibeFindAllCreateResults(findAll);
    if (resultsLayout == NULL)
        return NULL;

    layout = VGroup,
        Child, HGroup,

            /* Linke Seitenleiste: Projekt und Dateien */
            Child, VGroup,
                GroupFrameT("Projekt"),
                Child, projectTreeView = NListviewObject,
                    MUIA_NListview_NList, projectTree = NListtreeObject,
                        MUIA_NListtree_TreeColumn, 0,
                        MUIA_NListtree_Title, FALSE,
                        MUIA_NListtree_EmptyNodes, FALSE,
                        MUIA_NListtree_MultiSelect,
                        MUIV_NListtree_MultiSelect_None,
                    End,
                    MUIA_Weight, 100,
                End,
                MUIA_Weight, 15,
                MUIA_VertWeight, 100,
            End,

            /* Mitte: Editor oben, Ausgabe unten */
            Child, VGroup,

                Child, VGroup,
                    GroupFrameT("Editor"),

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

                Child, VGroup,
                    GroupFrameT("Ausgabe"),
                    Child, bottomPages = RegisterGroup(bottomTabs),
                        Child, VGroup,
                            Child, TextObject,
                                MUIA_Text_Contents, "Bereit",
                            End,
                            Child, RectangleObject,
                                MUIA_Weight, 100,
                            End,
                        End,
                        Child, resultsLayout,
                        Child, VGroup,
                            Child, TextObject,
                                MUIA_Text_Contents,
                                "Noch keine Debugging-Informationen",
                            End,
                            Child, RectangleObject,
                                MUIA_Weight, 100,
                            End,
                        End,
                        Child, shellLayout,
                        MUIA_Weight, 100,
                    End,
                    MUIA_HorizWeight, 100,
                    MUIA_VertWeight, 25,
                End,

                MUIA_Weight, 70,
                MUIA_VertWeight, 100,
            End,

            /* Rechte Seitenleiste: Informationen */
            Child, VGroup,
                GroupFrameT("Informationen"),
                Child, rightPages = RegisterGroup(rightTabs),
                    Child, VGroup,
                        Child, TextObject,
                            MUIA_Text_Contents,
                            "Funktionen",
                        End,
                        Child, RectangleObject,
                            MUIA_Weight, 100,
                        End,
                    End,
                    Child, VGroup,
                        Child, TextObject,
                            MUIA_Text_Contents,
                            "Strings",
                        End,
                        Child, RectangleObject,
                            MUIA_Weight, 100,
                        End,
                    End,
                    Child, VGroup,
                        Child, TextObject,
                            MUIA_Text_Contents,
                            "Symbole",
                        End,
                        Child, RectangleObject,
                            MUIA_Weight, 100,
                        End,
                    End,
                    MUIA_Weight, 100,
                End,
                MUIA_Weight, 15,
                MUIA_VertWeight, 100,
            End,
        End,
        MUIA_Weight, 100,

        /* Statusanzeige bleibt unterhalb der gesamten Aufteilung */
        Child, statusText = TextObject,
            MUIA_Text_Contents,
            "Bereit  |  Zeile 1  |  Spalte 1",
            MUIA_Weight, 0,
        End,
    End;

    if (layout == NULL || projectTree == NULL || projectTreeView == NULL ||
        tabsGroup == NULL || pageGroup == NULL || rightPages == NULL ||
        bottomPages == NULL || statusText == NULL)
        return NULL;

    findAll->bottomPages = bottomPages;

    if (tabsGroupOut != NULL)
        *tabsGroupOut = tabsGroup;
    if (pageGroupOut != NULL)
        *pageGroupOut = pageGroup;
    if (statusTextOut != NULL)
        *statusTextOut = statusText;

    return layout;
}

/* Hauptfenster zentral erzeugen. */
Object *AvibeCreateEditorWindow(Object *layout)
{
    if (layout == NULL)
        return NULL;

    if (AVIBE_WINDOW_PUBLIC_SCREEN != NULL)
    {
        return WindowObject,
            MUIA_Window_Title, AVIBE_WINDOW_TITLE,
            MUIA_Window_PublicScreen, AVIBE_WINDOW_PUBLIC_SCREEN,
            MUIA_Window_LeftEdge, AVIBE_WINDOW_LEFT,
            MUIA_Window_TopEdge, AVIBE_WINDOW_TOP,
            MUIA_Window_Width, AVIBE_WINDOW_WIDTH,
            MUIA_Window_Height, AVIBE_WINDOW_HEIGHT,
            WindowContents, layout,
        End;
    }

    return WindowObject,
        MUIA_Window_Title, AVIBE_WINDOW_TITLE,
        MUIA_Window_LeftEdge, AVIBE_WINDOW_LEFT,
        MUIA_Window_TopEdge, AVIBE_WINDOW_TOP,
        MUIA_Window_Width, AVIBE_WINDOW_WIDTH,
        MUIA_Window_Height, AVIBE_WINDOW_HEIGHT,
        WindowContents, layout,
    End;
}

Object *AvibeCreateAboutWindow(void)
{
    /*
     * Aboutbox.mcc liest Name, Version, Autor, Copyright und Beschreibung aus
     * den MUIA_Application_#?-Attributen der Anwendung; das Fenster muss daher
     * erst nach dem Erzeugen der Anwendung per OM_ADDMEMBER angefuegt werden.
     * Format und Zeichensatz (ISO Latin1) siehe MCC_Aboutbox.doc.
     */
    static CONST_STRPTR credits =
        "\33b%a\33n\n"
        "\tAvibeEditor.mcc (abgeleitet von TextEditor.mcc, LGPL)\n"
        "\tNList.mcc, NListview.mcc, NListtree.mcc";

    return AboutboxObject,
        MUIA_Aboutbox_Credits, credits,
    End;
}
