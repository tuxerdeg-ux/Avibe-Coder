#define __USE_INLINE__

#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>
#include <libraries/asl.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "avibe_log.h"
#include "avibe_prefs.h"
#include "avibe_ui_state.h"

/* Einstellungen, die neue Editoren bzw. die Shell-Ausgabe erhalten. */
static struct AvibeEditorSettings AvibeCurrentEditorSettings;
static struct AvibeEditorSettings AvibeCurrentShellSettings;

static STRPTR AvibePrefsPageNames[] =
{
    (STRPTR)"Allgemein",
    (STRPTR)"Editor",
    (STRPTR)"Shell",
    (STRPTR)"Development",
    NULL
};

#define AVIBE_PREFS_PAGE_EDITOR 1
#define AVIBE_PREFS_PAGE_SHELL  2

/* ------------------------------------------------------------------------ */
/* Werte                                                                    */
/* ------------------------------------------------------------------------ */

void AvibePrefsDefaults(struct AvibePrefs *prefs)
{
    memset(prefs, 0, sizeof(*prefs));
    prefs->tabSize = 4;
    prefs->fontName[0] = '\0';
    prefs->fontSize = 8;
    snprintf(prefs->textColor, sizeof(prefs->textColor), "m5");
    snprintf(prefs->backgroundColor, sizeof(prefs->backgroundColor), "m2");
    snprintf(prefs->markedColor, sizeof(prefs->markedColor), "m6");
    prefs->cursorWidth = 6;
    prefs->cursorBlink = 0;
}

static ULONG AvibePrefsClamp(ULONG value, ULONG low, ULONG high)
{
    if (value < low)
        return low;
    if (value > high)
        return high;
    return value;
}

/* Nur druckbare ASCII-Zeichen und eine feste Obergrenze zulassen. */
static void AvibePrefsCopyText(char *dest, ULONG size, const char *source)
{
    ULONG length = 0;

    while (*source != '\0' && length + 1 < size)
    {
        unsigned char c = (unsigned char)*source++;

        if (c >= 32 && c < 127)
            dest[length++] = (char)c;
    }
    dest[length] = '\0';
}

/* Ein Wert fuer Stifte darf nicht leer sein. */
static void AvibePrefsCopyPen(char *dest, ULONG size, const char *source,
                              const char *fallback)
{
    AvibePrefsCopyText(dest, size, source);
    if (dest[0] == '\0')
        AvibePrefsCopyText(dest, size, fallback);
}

static void AvibePrefsSanitize(struct AvibePrefs *prefs)
{
    struct AvibePrefs defaults;

    AvibePrefsDefaults(&defaults);
    prefs->tabSize = AvibePrefsClamp(prefs->tabSize, 2, 12);
    prefs->fontSize = AvibePrefsClamp(prefs->fontSize, 4, 48);
    prefs->cursorWidth = AvibePrefsClamp(prefs->cursorWidth, 1, 6);
    prefs->cursorBlink = prefs->cursorBlink != 0 ? 1 : 0;
    prefs->fontName[sizeof(prefs->fontName) - 1] = '\0';
    AvibePrefsCopyPen(prefs->textColor, sizeof(prefs->textColor),
                      prefs->textColor, defaults.textColor);
    AvibePrefsCopyPen(prefs->backgroundColor, sizeof(prefs->backgroundColor),
                      prefs->backgroundColor, defaults.backgroundColor);
    AvibePrefsCopyPen(prefs->markedColor, sizeof(prefs->markedColor),
                      prefs->markedColor, defaults.markedColor);
}

/* Eine Zeile "schluessel=wert" auswerten; prefix ist "" oder "shell_". */
static BOOL AvibePrefsParseLine(struct AvibePrefs *prefs, const char *prefix,
                                const char *key, const char *value)
{
    ULONG length = (ULONG)strlen(prefix);

    if (strncmp(key, prefix, length) != 0)
        return FALSE;
    key += length;

    if (strcmp(key, "tabsize") == 0)
        prefs->tabSize = (ULONG)strtoul(value, NULL, 10);
    else if (strcmp(key, "fontname") == 0)
        AvibePrefsCopyText(prefs->fontName, sizeof(prefs->fontName), value);
    else if (strcmp(key, "fontsize") == 0)
        prefs->fontSize = (ULONG)strtoul(value, NULL, 10);
    else if (strcmp(key, "textcolor") == 0)
        AvibePrefsCopyText(prefs->textColor, sizeof(prefs->textColor), value);
    else if (strcmp(key, "backgroundcolor") == 0)
        AvibePrefsCopyText(prefs->backgroundColor,
                           sizeof(prefs->backgroundColor), value);
    else if (strcmp(key, "markedcolor") == 0)
        AvibePrefsCopyText(prefs->markedColor, sizeof(prefs->markedColor),
                           value);
    else if (strcmp(key, "cursorwidth") == 0)
        prefs->cursorWidth = (ULONG)strtoul(value, NULL, 10);
    else if (strcmp(key, "cursorblink") == 0)
        prefs->cursorBlink = (ULONG)strtoul(value, NULL, 10);
    else
        return FALSE;

    return TRUE;
}

BOOL AvibePrefsLoad(struct AvibePrefs *prefs, struct AvibePrefs *shellPrefs)
{
    FILE *file;
    char line[160];
    BOOL found = FALSE;

    AvibePrefsDefaults(prefs);
    AvibePrefsDefaults(shellPrefs);

    file = fopen(AVIBE_PREFS_FILE, "r");
    if (file == NULL)
        return FALSE;

    while (fgets(line, sizeof(line), file) != NULL)
    {
        char *value = strchr(line, '=');
        char *end;

        if (value == NULL)
            continue;
        *value++ = '\0';

        /* Zeilenende entfernen. */
        end = value + strlen(value);
        while (end > value && (end[-1] == '\n' || end[-1] == '\r'))
            *--end = '\0';

        /* "shell_" zuerst pruefen: der Editor kennt keinen Schluessel mit
           diesem Praefix, die Shell-Schluessel duerfen dort nicht landen. */
        if (AvibePrefsParseLine(shellPrefs, "shell_", line, value))
            found = TRUE;
        else if (strncmp(line, "shell_", 6) != 0 &&
                 AvibePrefsParseLine(prefs, "", line, value))
            found = TRUE;
    }

    fclose(file);
    AvibePrefsSanitize(prefs);
    AvibePrefsSanitize(shellPrefs);
    return found;
}

static void AvibePrefsWriteBlock(FILE *file, const char *prefix,
                                 const struct AvibePrefs *prefs)
{
    fprintf(file, "%stabsize=%lu\n", prefix, (unsigned long)prefs->tabSize);
    fprintf(file, "%sfontname=%s\n", prefix, prefs->fontName);
    fprintf(file, "%sfontsize=%lu\n", prefix, (unsigned long)prefs->fontSize);
    fprintf(file, "%stextcolor=%s\n", prefix, prefs->textColor);
    fprintf(file, "%sbackgroundcolor=%s\n", prefix, prefs->backgroundColor);
    fprintf(file, "%smarkedcolor=%s\n", prefix, prefs->markedColor);
    fprintf(file, "%scursorwidth=%lu\n", prefix,
            (unsigned long)prefs->cursorWidth);
    fprintf(file, "%scursorblink=%lu\n", prefix,
            (unsigned long)prefs->cursorBlink);
}

BOOL AvibePrefsSave(const struct AvibePrefs *prefs,
                    const struct AvibePrefs *shellPrefs)
{
    FILE *file = fopen(AVIBE_PREFS_FILE, "w");
    int failed;

    if (file == NULL)
        return FALSE;

    AvibePrefsWriteBlock(file, "", prefs);
    AvibePrefsWriteBlock(file, "shell_", shellPrefs);

    failed = ferror(file);
    if (fclose(file) != 0)
        failed = 1;
    return failed == 0;
}

void AvibePrefsToEditor(const struct AvibePrefs *prefs,
                        struct AvibeEditorSettings *settings)
{
    memset(settings, 0, sizeof(*settings));

    settings->flags = AVIBE_EDSET_TABSIZE | AVIBE_EDSET_CURSORWIDTH |
                      AVIBE_EDSET_BLINKSPEED | AVIBE_EDSET_TEXTCOLOR |
                      AVIBE_EDSET_BACKGROUND | AVIBE_EDSET_MARKEDCOLOR;
    settings->tabSize = prefs->tabSize;
    settings->cursorWidth = prefs->cursorWidth;
    /* Ein Schritt sind 25 ms; 10 Schritte = Cursor wechselt alle 250 ms. */
    settings->blinkSpeed = prefs->cursorBlink != 0 ? 10 : 0;
    snprintf(settings->textColor, sizeof(settings->textColor), "%s",
             prefs->textColor);
    snprintf(settings->backgroundColor, sizeof(settings->backgroundColor), "%s",
             prefs->backgroundColor);
    snprintf(settings->markedColor, sizeof(settings->markedColor), "%s",
             prefs->markedColor);

    /* Ohne Schriftname gilt die Festbreitenschrift des Systems. */
    if (prefs->fontName[0] != '\0')
    {
        settings->flags |= AVIBE_EDSET_FONT;
        snprintf(settings->fixedFont, sizeof(settings->fixedFont), "%s/%lu",
                 prefs->fontName, (unsigned long)prefs->fontSize);
    }
}

const struct AvibeEditorSettings *AvibePrefsEditorSettings(void)
{
    return &AvibeCurrentEditorSettings;
}

const struct AvibeEditorSettings *AvibePrefsShellSettings(void)
{
    return &AvibeCurrentShellSettings;
}

void AvibePrefsInit(struct AvibePrefsWindow *pw)
{
    if (!AvibePrefsLoad(&pw->prefs, &pw->shellPrefs))
        AVIBE_LOG("Einstellungen: keine Datei, Standardwerte\n");
    AvibePrefsToEditor(&pw->prefs, &AvibeCurrentEditorSettings);
    AvibePrefsToEditor(&pw->shellPrefs, &AvibeCurrentShellSettings);
}

/* ------------------------------------------------------------------------ */
/* Fenster                                                                  */
/* ------------------------------------------------------------------------ */

static Object *AvibePrefsNewPen(CONST_STRPTR title)
{
    return PoppenObject,
        MUIA_Window_Title, title,
        MUIA_CycleChain, TRUE,
    End;
}

static Object *AvibePrefsNewSlider(LONG low, LONG high, LONG value)
{
    return SliderObject,
        MUIA_Numeric_Min, low,
        MUIA_Numeric_Max, high,
        MUIA_Numeric_Value, value,
        MUIA_CycleChain, TRUE,
    End;
}

/*
 * Seite mit den Bedienelementen fuer Editor oder Shell. fontButton liefert
 * den Knopf "Waehlen..." zurueck, damit der Aufrufer ihn mit seiner ReturnID
 * verbinden kann. Die Shell hat keine Tabbreite.
 */
static Object *AvibePrefsBuildPage(struct AvibePrefsControls *c, BOOL withTab,
                                   Object **fontButton)
{
    Object *page;
    Object *tabRowLabel = NULL;

    memset(c, 0, sizeof(*c));
    if (withTab)
        c->tabSlider = AvibePrefsNewSlider(2, 12, 4);
    c->fontSizeSlider = AvibePrefsNewSlider(4, 48, 8);
    c->cursorSlider = AvibePrefsNewSlider(1, 6, 6);
    c->textPen = AvibePrefsNewPen("Textfarbe");
    c->backgroundPen = AvibePrefsNewPen("Hintergrundfarbe");
    c->markedPen = AvibePrefsNewPen("Farbe der Auswahl");
    if (withTab)
        tabRowLabel = Label("Tabbreite:");

    page = VGroup,
        GroupFrame,
        Child, ColGroup(2),
            Child, withTab ? tabRowLabel : (Object *)HSpace(0),
            Child, withTab ? c->tabSlider : (Object *)HSpace(0),
            Child, Label("Schriftart:"),
            Child, HGroup,
                Child, c->fontString = StringObject,
                    StringFrame,
                    MUIA_String_MaxLen, AVIBE_PREFS_FONTLEN,
                    MUIA_CycleChain, TRUE,
                End,
                Child, *fontButton = SimpleButton("Waehlen..."),
            End,
            Child, Label("Schriftgroesse:"),
            Child, c->fontSizeSlider,
            Child, Label("Textfarbe:"),
            Child, c->textPen,
            Child, Label("Hintergrund:"),
            Child, c->backgroundPen,
            Child, Label("Auswahl:"),
            Child, c->markedPen,
            Child, Label("Cursorbreite:"),
            Child, c->cursorSlider,
            Child, Label("Cursor blinkt:"),
            Child, HGroup,
                Child, c->blinkCheck = CheckMark(FALSE),
                Child, HSpace(0),
            End,
        End,
        Child, HVSpace,
    End;

    return page;
}

static BOOL AvibePrefsControlsValid(const struct AvibePrefsControls *c,
                                    BOOL withTab)
{
    return c->fontString != NULL && c->fontSizeSlider != NULL &&
           c->textPen != NULL && c->backgroundPen != NULL &&
           c->markedPen != NULL && c->cursorSlider != NULL &&
           c->blinkCheck != NULL && (!withTab || c->tabSlider != NULL);
}

Object *AvibePrefsCreateWindow(struct AvibePrefsWindow *pw)
{
    Object *window;
    Object *pageList;
    Object *pages;
    Object *editorPage;
    Object *shellPage;
    Object *editorFontButton = NULL;
    Object *shellFontButton = NULL;
    Object *applyButton;
    Object *saveButton;
    Object *resetButton;

    editorPage = AvibePrefsBuildPage(&pw->editorControls, TRUE,
                                     &editorFontButton);
    shellPage = AvibePrefsBuildPage(&pw->shellControls, FALSE,
                                    &shellFontButton);
    if (editorPage == NULL || shellPage == NULL ||
        !AvibePrefsControlsValid(&pw->editorControls, TRUE) ||
        !AvibePrefsControlsValid(&pw->shellControls, FALSE) ||
        editorFontButton == NULL || shellFontButton == NULL)
    {
        if (editorPage != NULL)
            MUI_DisposeObject(editorPage);
        if (shellPage != NULL)
            MUI_DisposeObject(shellPage);
        return NULL;
    }

    window = WindowObject,
        MUIA_Window_Title, "Avibe Einstellungen",
        MUIA_Window_Width, 640,
        MUIA_Window_Height, 400,
        WindowContents, VGroup,
            /* Kopfzeile */
            Child, TextObject,
                TextFrame,
                MUIA_Background, MUII_TextBack,
                MUIA_Text_PreParse, "\33c\33b",
                MUIA_Text_Contents, "Avibe Einstellungen",
                MUIA_VertWeight, 0,
            End,
            /* links die Seitenliste, rechts die gewaehlte Seite */
            Child, HGroup,
                Child, ListviewObject,
                    MUIA_HorizWeight, 25,
                    MUIA_Listview_List, pageList = ListObject,
                        InputListFrame,
                        MUIA_List_SourceArray, AvibePrefsPageNames,
                        MUIA_CycleChain, TRUE,
                    End,
                End,
                Child, pages = GroupObject,
                    MUIA_HorizWeight, 75,
                    MUIA_Group_PageMode, TRUE,
                    Child, VGroup,
                        GroupFrame,
                        Child, TextObject,
                            MUIA_Text_Contents,
                            "Allgemeine Einstellungen folgen spaeter.",
                        End,
                        Child, HVSpace,
                    End,
                    Child, editorPage,
                    Child, shellPage,
                    Child, VGroup,
                        GroupFrame,
                        Child, TextObject,
                            MUIA_Text_Contents,
                            "Einstellungen fuer die Entwicklung folgen spaeter.",
                        End,
                        Child, HVSpace,
                    End,
                End,
            End,
            /* Knopfleiste */
            Child, HGroup,
                Child, applyButton = SimpleButton("Anwenden"),
                Child, saveButton = SimpleButton("Speichern"),
                Child, HSpace(0),
                Child, resetButton = SimpleButton("Zuruecksetzen"),
            End,
        End,
    End;

    if (window == NULL || pageList == NULL || pages == NULL ||
        applyButton == NULL || saveButton == NULL || resetButton == NULL)
    {
        if (window != NULL)
            MUI_DisposeObject(window);
        return NULL;
    }

    pw->window = window;
    pw->pageList = pageList;
    pw->pages = pages;

    /* Seitenwechsel: Auswahl in der Liste schaltet die Seite um. */
    DoMethod(pageList, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime,
             pages, 3, MUIM_Set, MUIA_Group_ActivePage, MUIV_TriggerValue);
    set(pageList, MUIA_List_Active, AVIBE_PREFS_PAGE_EDITOR);
    set(pages, MUIA_Group_ActivePage, AVIBE_PREFS_PAGE_EDITOR);

    DoMethod(applyButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_PREFS_APPLY);
    DoMethod(saveButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_PREFS_SAVE);
    DoMethod(resetButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_PREFS_RESET);
    DoMethod(editorFontButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_PREFS_FONT);
    DoMethod(shellFontButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_PREFS_SHELLFONT);
    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_PREFS_CLOSE);
    return window;
}

void AvibePrefsAttach(struct AvibePrefsWindow *pw, Object *app)
{
    pw->app = app;
}

/* Bedienelemente mit Werten fuellen. */
static void AvibePrefsToControls(const struct AvibePrefsControls *c,
                                 const struct AvibePrefs *prefs)
{
    struct MUI_PenSpec spec;

    if (c->tabSlider != NULL)
        set(c->tabSlider, MUIA_Numeric_Value, prefs->tabSize);
    set(c->fontString, MUIA_String_Contents, prefs->fontName);
    set(c->fontSizeSlider, MUIA_Numeric_Value, prefs->fontSize);
    set(c->cursorSlider, MUIA_Numeric_Value, prefs->cursorWidth);
    set(c->blinkCheck, MUIA_Selected, prefs->cursorBlink != 0 ? TRUE : FALSE);

    memset(&spec, 0, sizeof(spec));
    snprintf(spec.buf, sizeof(spec.buf), "%s", prefs->textColor);
    set(c->textPen, MUIA_Pendisplay_Spec, (ULONG)&spec);
    memset(&spec, 0, sizeof(spec));
    snprintf(spec.buf, sizeof(spec.buf), "%s", prefs->backgroundColor);
    set(c->backgroundPen, MUIA_Pendisplay_Spec, (ULONG)&spec);
    memset(&spec, 0, sizeof(spec));
    snprintf(spec.buf, sizeof(spec.buf), "%s", prefs->markedColor);
    set(c->markedPen, MUIA_Pendisplay_Spec, (ULONG)&spec);
}

static void AvibePrefsReadPen(Object *pen, char *dest, ULONG size)
{
    ULONG spec = 0;

    GetAttr(MUIA_Pendisplay_Spec, pen, &spec);
    if (spec != 0)
    {
        char text[AVIBE_PREFS_PENLEN];

        /* buf ist nicht zwingend nullterminiert: begrenzt kopieren. */
        memcpy(text, ((struct MUI_PenSpec *)spec)->buf, sizeof(text));
        text[sizeof(text) - 1] = '\0';
        AvibePrefsCopyText(dest, size, text);
    }
}

/* Werte aus den Bedienelementen lesen. */
static void AvibePrefsFromControls(const struct AvibePrefsControls *c,
                                   struct AvibePrefs *prefs)
{
    ULONG value = 0;

    if (c->tabSlider != NULL)
    {
        GetAttr(MUIA_Numeric_Value, c->tabSlider, &value);
        prefs->tabSize = value;
    }

    value = 0;
    GetAttr(MUIA_String_Contents, c->fontString, &value);
    if (value != 0)
    {
        char name[AVIBE_PREFS_FONTLEN];
        ULONG length;

        AvibePrefsCopyText(name, sizeof(name), (const char *)value);
        /* ".font" und eine Groessenangabe "/8" gehoeren nicht in den Namen. */
        length = (ULONG)strlen(name);
        if (length > 5 && strcmp(name + length - 5, ".font") == 0)
            name[length - 5] = '\0';
        {
            char *slash = strchr(name, '/');

            if (slash != NULL)
                *slash = '\0';
        }
        snprintf(prefs->fontName, sizeof(prefs->fontName), "%s", name);
    }

    value = 0;
    GetAttr(MUIA_Numeric_Value, c->fontSizeSlider, &value);
    prefs->fontSize = value;

    AvibePrefsReadPen(c->textPen, prefs->textColor, sizeof(prefs->textColor));
    AvibePrefsReadPen(c->backgroundPen, prefs->backgroundColor,
                      sizeof(prefs->backgroundColor));
    AvibePrefsReadPen(c->markedPen, prefs->markedColor,
                      sizeof(prefs->markedColor));

    value = 0;
    GetAttr(MUIA_Numeric_Value, c->cursorSlider, &value);
    prefs->cursorWidth = value;

    value = 0;
    GetAttr(MUIA_Selected, c->blinkCheck, &value);
    prefs->cursorBlink = value != 0 ? 1 : 0;

    AvibePrefsSanitize(prefs);
}

void AvibePrefsShow(struct AvibePrefsWindow *pw)
{
    if (pw->window == NULL)
        return;

    AvibePrefsToControls(&pw->editorControls, &pw->prefs);
    AvibePrefsToControls(&pw->shellControls, &pw->shellPrefs);
    set(pw->window, MUIA_Window_Open, TRUE);
    DoMethod(pw->window, MUIM_Window_ToFront);
}

/* Schriftdialog (nur Festbreitenschriften); Ergebnis in die Bedienelemente. */
static void AvibePrefsChooseFont(struct AvibePrefsWindow *pw,
                                 const struct AvibePrefsControls *c)
{
    struct FontRequester *requester;
    ULONG rawWindow = 0;
    ULONG size = 8;
    ULONG current = 0;
    char name[AVIBE_PREFS_FONTLEN + 8];

    GetAttr(MUIA_Window_Window, pw->window, &rawWindow);
    GetAttr(MUIA_Numeric_Value, c->fontSizeSlider, &size);
    GetAttr(MUIA_String_Contents, c->fontString, &current);

    snprintf(name, sizeof(name), "%s.font",
             (current != 0 && ((const char *)current)[0] != '\0')
                 ? (const char *)current : "topaz");

    requester = (struct FontRequester *)MUI_AllocAslRequestTags(ASL_FontRequest,
        TAG_DONE);
    if (requester == NULL)
    {
        AvibeUiShowMessage(pw->app, pw->window, "Schriftart",
                           "Der Schriftdialog konnte nicht erstellt werden.");
        return;
    }

    if (MUI_AslRequestTags(requester,
            ASLFO_Window, rawWindow,
            ASLFO_SleepWindow, TRUE,
            ASLFO_TitleText, "Festbreitenschrift waehlen",
            ASLFO_FixedWidthOnly, TRUE,
            ASLFO_InitialName, name,
            ASLFO_InitialSize, (LONG)size,
            TAG_DONE))
    {
        if (requester->fo_Attr.ta_Name != NULL)
        {
            char chosen[AVIBE_PREFS_FONTLEN];
            ULONG length;

            AvibePrefsCopyText(chosen, sizeof(chosen),
                               requester->fo_Attr.ta_Name);
            length = (ULONG)strlen(chosen);
            if (length > 5 && strcmp(chosen + length - 5, ".font") == 0)
                chosen[length - 5] = '\0';
            set(c->fontString, MUIA_String_Contents, chosen);
            set(c->fontSizeSlider, MUIA_Numeric_Value,
                (ULONG)AvibePrefsClamp(requester->fo_Attr.ta_YSize, 4, 48));
        }
    }

    MUI_FreeAslRequest(requester);
}

enum AvibePrefsResult AvibePrefsHandle(struct AvibePrefsWindow *pw,
                                       LONG returnID)
{
    struct AvibePrefs prefs;
    ULONG page = 0;

    switch (returnID)
    {
        case AVIBE_ID_PREFS_APPLY:
        case AVIBE_ID_PREFS_SAVE:
            AvibePrefsFromControls(&pw->editorControls, &pw->prefs);
            AvibePrefsFromControls(&pw->shellControls, &pw->shellPrefs);
            AvibePrefsToEditor(&pw->prefs, &AvibeCurrentEditorSettings);
            AvibePrefsToEditor(&pw->shellPrefs, &AvibeCurrentShellSettings);
            if (returnID == AVIBE_ID_PREFS_SAVE &&
                !AvibePrefsSave(&pw->prefs, &pw->shellPrefs))
                AvibeUiShowMessage(pw->app, pw->window, "Speichern",
                                   "Die Einstellungen konnten nicht nach "
                                   AVIBE_PREFS_FILE " geschrieben werden.");
            return AVIBE_PREFS_APPLY;

        case AVIBE_ID_PREFS_RESET:
            /*
             * Nur die Bedienelemente der gerade sichtbaren Seite; erst
             * "Anwenden" uebernimmt die Werte.
             */
            AvibePrefsDefaults(&prefs);
            GetAttr(MUIA_Group_ActivePage, pw->pages, &page);
            if (page == AVIBE_PREFS_PAGE_EDITOR)
                AvibePrefsToControls(&pw->editorControls, &prefs);
            else if (page == AVIBE_PREFS_PAGE_SHELL)
                AvibePrefsToControls(&pw->shellControls, &prefs);
            return AVIBE_PREFS_DONE;

        case AVIBE_ID_PREFS_FONT:
            AvibePrefsChooseFont(pw, &pw->editorControls);
            return AVIBE_PREFS_DONE;

        case AVIBE_ID_PREFS_SHELLFONT:
            AvibePrefsChooseFont(pw, &pw->shellControls);
            return AVIBE_PREFS_DONE;

        case AVIBE_ID_PREFS_CLOSE:
            set(pw->window, MUIA_Window_Open, FALSE);
            return AVIBE_PREFS_DONE;

        default:
            return AVIBE_PREFS_NOT_MINE;
    }
}
