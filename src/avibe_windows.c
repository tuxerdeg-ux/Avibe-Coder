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

Object *AvibeCreateEditorLayout(Object **tabsGroupOut, Object **pageGroupOut,
                                Object **statusTextOut)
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

    if (tabsGroupOut != NULL)
        *tabsGroupOut = NULL;
    if (pageGroupOut != NULL)
        *pageGroupOut = NULL;
    if (statusTextOut != NULL)
        *statusTextOut = NULL;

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
                        Child, VGroup,
                            Child, TextObject,
                                MUIA_Text_Contents, "Noch keine Ausgaben",
                            End,
                            Child, RectangleObject,
                                MUIA_Weight, 100,
                            End,
                        End,
                        Child, VGroup,
                            Child, TextObject,
                                MUIA_Text_Contents,
                                "Noch keine Debugging-Informationen",
                            End,
                            Child, RectangleObject,
                                MUIA_Weight, 100,
                            End,
                        End,
                        Child, VGroup,
                            Child, TextObject,
                                MUIA_Text_Contents,
                                "Terminal (Shell) noch nicht aktiv",
                            End,
                            Child, RectangleObject,
                                MUIA_Weight, 100,
                            End,
                        End,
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

    if (tabsGroupOut != NULL)
        *tabsGroupOut = tabsGroup;
    if (pageGroupOut != NULL)
        *pageGroupOut = pageGroup;
    if (statusTextOut != NULL)
        *statusTextOut = statusText;

    return layout;
}

Object *AvibeCreateSearchWindow(Object **findStringOut,
                                Object **replaceStringOut,
                                Object **caseSensitiveOut,
                                Object **searchModeOut,
                                Object **backwardsOut,
                                Object **wrapOut,
                                Object **findButtonOut,
                                Object **replaceButtonOut,
                                Object **closeButtonOut)
{
    static STRPTR searchModes[] =
    {
        "Normal",
        "DOS-Muster",
        NULL
    };
    Object *findString = NULL;
    Object *replaceString = NULL;
    Object *caseSensitive = NULL;
    Object *searchMode = NULL;
    Object *backwards = NULL;
    Object *wrap = NULL;
    Object *findButton = NULL;
    Object *replaceButton = NULL;
    Object *closeButton = NULL;
    Object *window;

    if (findStringOut != NULL)
        *findStringOut = NULL;
    if (replaceStringOut != NULL)
        *replaceStringOut = NULL;
    if (caseSensitiveOut != NULL)
        *caseSensitiveOut = NULL;
    if (searchModeOut != NULL)
        *searchModeOut = NULL;
    if (backwardsOut != NULL)
        *backwardsOut = NULL;
    if (wrapOut != NULL)
        *wrapOut = NULL;
    if (findButtonOut != NULL)
        *findButtonOut = NULL;
    if (replaceButtonOut != NULL)
        *replaceButtonOut = NULL;
    if (closeButtonOut != NULL)
        *closeButtonOut = NULL;

    window = WindowObject,
        MUIA_Window_Title, "Suchen und Ersetzen",
        MUIA_Window_Width, 460,
        WindowContents, VGroup,
            Child, ColGroup(2),
                Child, Label("Suchen nach:"),
                Child, findString = StringObject,
                    StringFrame,
                    MUIA_String_Contents, "",
                    MUIA_String_MaxLen, 121,
                    MUIA_CycleChain, TRUE,
                End,
                Child, Label("Ersetzen durch:"),
                Child, replaceString = StringObject,
                    StringFrame,
                    MUIA_String_Contents, "",
                    MUIA_String_MaxLen, 256,
                    MUIA_CycleChain, TRUE,
                End,
            End,
            Child, HGroup,
                Child, backwards = CheckMark(FALSE),
                Child, Label("Rueckwaerts suchen"),
            End,
            Child, HGroup,
                Child, wrap = CheckMark(TRUE),
                Child, Label("Am anderen Ende weitersuchen"),
            End,
            Child, HGroup,
                Child, caseSensitive = CheckMark(FALSE),
                Child, Label("Gross-/Kleinschreibung beachten"),
            End,
            Child, VGroup,
                GroupFrameT("Suchmodus"),
                Child, searchMode = RadioObject,
                    MUIA_Radio_Entries, searchModes,
                    MUIA_Radio_Active, 0,
                    MUIA_CycleChain, TRUE,
                End,
            End,
            Child, HGroup,
                Child, findButton = SimpleButton("Suchen"),
                Child, replaceButton = SimpleButton("Ersetzen"),
                Child, closeButton = SimpleButton("Schliessen"),
            End,
        End,
    End;

    if (window == NULL || findString == NULL || replaceString == NULL ||
        caseSensitive == NULL || searchMode == NULL || backwards == NULL ||
        wrap == NULL || findButton == NULL ||
        replaceButton == NULL || closeButton == NULL)
        return NULL;

    if (findStringOut != NULL)
        *findStringOut = findString;
    if (replaceStringOut != NULL)
        *replaceStringOut = replaceString;
    if (caseSensitiveOut != NULL)
        *caseSensitiveOut = caseSensitive;
    if (searchModeOut != NULL)
        *searchModeOut = searchMode;
    if (backwardsOut != NULL)
        *backwardsOut = backwards;
    if (wrapOut != NULL)
        *wrapOut = wrap;
    if (findButtonOut != NULL)
        *findButtonOut = findButton;
    if (replaceButtonOut != NULL)
        *replaceButtonOut = replaceButton;
    if (closeButtonOut != NULL)
        *closeButtonOut = closeButton;

    return window;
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
        "\tTextEditor.mcc (Basis von AvibeEditor.mcc)\n"
        "\tNList.mcc, NListview.mcc, NListtree.mcc";

    return AboutboxObject,
        MUIA_Aboutbox_Credits, credits,
    End;
}
