#define __USE_INLINE__
#include <exec/types.h>
#include <exec/exec.h>
#include <exec/exectags.h>
#include <intuition/intuition.h>
#include <intuition/iobsolete.h>
#include <libraries/mui.h>
#include <mui/TextEditor_mcc.h>

#ifdef AVIBE_DEV
#include <dos/dos.h>
#include <interfaces/dos.h>
#endif

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include "avibe_debounce.h"
#include "avibe_document.h"
#include "avibe_editor.h"
#include "avibe_log.h"
#include "avibe_menu.h"
#include "avibe_search.h"
#include "avibe_ui_state.h"
#include "avibe_setup.h"
#include "avibe_version.h"
#include "avibe_windows.h"

#ifdef AVIBE_DEV
/* Haengt die Dezimaldarstellung einer Zahl an das Debug-Protokoll an. */
static ULONG AvibeAppendNumber(char *buffer, ULONG offset, ULONG value)
{
    char digits[10];
    ULONG count = 0;

    do
    {
        digits[count++] = (char)('0' + value % 10);
        value /= 10;
    } while (value != 0 && count < sizeof(digits));

    while (count != 0)
        buffer[offset++] = digits[--count];

    return offset;
}

static struct Library *DOSLogBase = NULL;
static struct DOSIFace *IDosLog = NULL;
static BPTR AvibeLogFile = 0;

int AvibeLogOpen(void)
{
    DOSLogBase = OpenLibrary("dos.library", 0);
    if (DOSLogBase == NULL)
        return 0;

    IDosLog = (struct DOSIFace *)
        GetInterface(DOSLogBase, "main", 1, NULL);
    if (IDosLog == NULL)
    {
        CloseLibrary(DOSLogBase);
        DOSLogBase = NULL;
        return 0;
    }

    AvibeLogFile = IDosLog->Open(AVIBE_LOG_PATH, MODE_NEWFILE);
    if (AvibeLogFile == 0)
    {
        DropInterface((struct Interface *)IDosLog);
        IDosLog = NULL;
        CloseLibrary(DOSLogBase);
        DOSLogBase = NULL;
        return 0;
    }

    return 1;
}

void AvibeLog(const char *message, ULONG length)
{
    if (IDosLog != NULL && AvibeLogFile != 0)
    {
        IDosLog->Write(AvibeLogFile, (APTR)message, length);
        /*
         * Sofort auf die Platte schreiben: Bei einem Einfrieren (Busy-Loop oder
         * Absturz) soll genau die letzte Zeile vor dem Haenger erhalten
         * bleiben. Ohne Flush koennte sie noch im DOS-Puffer stehen und ginge
         * verloren.
         */
        (void)IDosLog->FFlush(AvibeLogFile);
    }
}

void AvibeLogEvent(const char *event, ULONG value)
{
    char line[128];
    ULONG length = 0;

    while (*event != '\0' && length < sizeof(line) - 24)
        line[length++] = *event++;

    line[length++] = ' ';
    line[length++] = '(';
    length = AvibeAppendNumber(line, length, value);
    line[length++] = ')';
    line[length++] = '\n';
    AvibeLog(line, length);
}

static void AvibeLogWindowSize(struct Window *window)
{
    char line[64];
    ULONG length = 0;
    const char *prefix = "Fenstergroesse nach Oeffnen: ";

    while (*prefix != '\0')
        line[length++] = *prefix++;

    length = AvibeAppendNumber(line, length, (ULONG)(UWORD)window->Width);
    line[length++] = 'x';
    length = AvibeAppendNumber(line, length, (ULONG)(UWORD)window->Height);
    line[length++] = '\n';
    AvibeLog(line, length);

    if (window->WScreen != NULL)
    {
        length = 0;
        prefix = "Bildschirmgroesse: ";
        while (*prefix != '\0')
            line[length++] = *prefix++;

        length = AvibeAppendNumber(line, length,
                                   (ULONG)(UWORD)window->WScreen->Width);
        line[length++] = 'x';
        length = AvibeAppendNumber(line, length,
                                   (ULONG)(UWORD)window->WScreen->Height);
        line[length++] = '\n';
        AvibeLog(line, length);
    }
}

static void AvibeLogMuiContentSize(Object *window)
{
    char line[64];
    ULONG width = 0;
    ULONG height = 0;
    ULONG length = 0;
    const char *prefix = "MUI-Innenmass nach Oeffnen: ";

    if (!GetAttr(MUIA_Window_Width, window, &width) ||
        !GetAttr(MUIA_Window_Height, window, &height))
    {
        AvibeLog("FEHLER: MUI-Innenmass nicht abrufbar\n",
                 sizeof("FEHLER: MUI-Innenmass nicht abrufbar\n") - 1);
        return;
    }

    while (*prefix != '\0')
        line[length++] = *prefix++;

    length = AvibeAppendNumber(line, length, width);
    line[length++] = 'x';
    length = AvibeAppendNumber(line, length, height);
    line[length++] = '\n';
    AvibeLog(line, length);
}

static void AvibeLogMinMax(const char *label, Object *object)
{
    struct MUI_MinMax limits;
    struct MUIP_AskMinMax request;
    char line[96];
    ULONG length = 0;

    limits.MinWidth = 0;
    limits.MinHeight = 0;
    limits.DefWidth = 0;
    limits.DefHeight = 0;
    limits.MaxWidth = 0;
    limits.MaxHeight = 0;
    request.MethodID = MUIM_AskMinMax;
    request.MinMaxInfo = &limits;
    IDoMethodA(object, (Msg)&request);

    while (*label != '\0')
        line[length++] = *label++;

    length = AvibeAppendNumber(line, length, (ULONG)(UWORD)limits.MinWidth);
    line[length++] = 'x';
    length = AvibeAppendNumber(line, length, (ULONG)(UWORD)limits.MinHeight);
    line[length++] = ' ';
    length = AvibeAppendNumber(line, length, (ULONG)(UWORD)limits.DefWidth);
    line[length++] = 'x';
    length = AvibeAppendNumber(line, length, (ULONG)(UWORD)limits.DefHeight);
    line[length++] = ' ';
    length = AvibeAppendNumber(line, length, (ULONG)(UWORD)limits.MaxWidth);
    line[length++] = 'x';
    length = AvibeAppendNumber(line, length, (ULONG)(UWORD)limits.MaxHeight);
    line[length++] = '\n';
    AvibeLog(line, length);
}

void AvibeLogClose(void)
{
    if (AvibeLogFile != 0)
    {
        IDosLog->Close(AvibeLogFile);
        AvibeLogFile = 0;
    }

    if (IDosLog != NULL)
    {
        DropInterface((struct Interface *)IDosLog);
        IDosLog = NULL;
    }

    if (DOSLogBase != NULL)
    {
        CloseLibrary(DOSLogBase);
        DOSLogBase = NULL;
    }
}
#endif

int __oslibversion = 0;
int __nocommandline = 1;

#define AVIBE_LINE_NUMBER_DEBOUNCE_US 250000UL

/*
 * Raeumt nach einem blockierenden ASL-Dateidialog die MUI-Warteschlange ab.
 * Waehrend des Dialogs (ASLFR_SleepWindow) kann MUI/Intuition eine weitere
 * ReturnID erzeugen. Ohne diesen Abgleich bleibt sie in der Hauptschleife
 * haengen; das Signal in sigs laesst Wait() dann sofort zurueckkehren und die
 * Schleife dreht heiss (Bild reagiert nicht mehr). ownID ist der Auftrag, der
 * den Dialog ausgeloest hat: ein unmittelbar wiederholter eigener Auftrag ist
 * ein Dialog-Artefakt und wird verworfen, jeder andere ReturnID wird fuer den
 * naechsten Schleifendurchlauf vorgemerkt.
 */
static void AvibeDrainAfterDialog(Object *app, LONG ownID, ULONG *sigs,
                                  LONG *pendingReturnID, BOOL *hasPendingReturnID)
{
    LONG id = (LONG)IDoMethod(app, MUIM_Application_NewInput, (APTR)sigs);

    if (id == ownID)
        AVIBE_LOG("MUI: doppelter Auftrag nach Dialog verworfen\n");
    else if (id != 0)
    {
        *pendingReturnID = id;
        *hasPendingReturnID = TRUE;
    }
}

int main(void)
{
    static STRPTR usedClasses[] =
    {
        "TextEditor.mcc",
        "NList.mcc",
        "NListview.mcc",
        "NListtree.mcc",
        NULL
    };
    Object *app = NULL;
    Object *wnd = NULL;
    Object *searchWnd = NULL;
    Object *aboutWnd = NULL;
    Object *menustrip = NULL;
    Object *layout = NULL;
    Object *editor = NULL;
    Object *lineNumbers = NULL;
    Object *lineNumbersMenuItem = NULL;
    Object *statusText = NULL;
    Object *saveItem = NULL;
    Object *saveAsItem = NULL;
    Object *quitItem = NULL;
    Object *undoItem = NULL;
    Object *redoItem = NULL;
    Object *cutItem = NULL;
    Object *copyItem = NULL;
    Object *findString = NULL;
    Object *replaceString = NULL;
    Object *caseSensitive = NULL;
    Object *searchMode = NULL;
    Object *backwards = NULL;
    Object *wrap = NULL;
    Object *findButton = NULL;
    Object *replaceButton = NULL;
    Object *closeSearchButton = NULL;
    struct AvibeDebounce lineNumberDebounce = { 0 };
    struct AvibeDocumentContext documentContext = { 0 };
    struct AvibeSearchState searchState = { 0 };
    ULONG sigs = 0;
    LONG pendingReturnID = 0;
    BOOL hasPendingReturnID = FALSE;
    STRPTR documentPath = NULL;
    BOOL running = TRUE;
    int result = 20;

#ifdef AVIBE_DEV
    (void)AvibeLogOpen();
#endif
    AVIBE_LOG("Avibe Coder gestartet\n");

    /* Betriebssystem-Libraries und Interfaces initialisieren. */
    {
        enum AvibeSetupError setupError = AvibeSetupOpen();

        switch (setupError)
        {
            case AVIBE_SETUP_OK:
                AVIBE_LOG("intuition.library, muimaster.library und "
                          "Interfaces bereit\n");
                break;
            case AVIBE_SETUP_INTUITION_LIBRARY:
                AVIBE_LOG("FEHLER: intuition.library konnte nicht "
                          "geoeffnet werden\n");
                goto cleanup;
            case AVIBE_SETUP_INTUITION_INTERFACE:
                AVIBE_LOG("FEHLER: Intuition-Interface fehlt\n");
                goto cleanup;
            case AVIBE_SETUP_MUI_LIBRARY:
                AVIBE_LOG("FEHLER: muimaster.library konnte nicht "
                          "geoeffnet werden\n");
                goto cleanup;
            case AVIBE_SETUP_MUI_INTERFACE:
                AVIBE_LOG("FEHLER: MUI-Interface fehlt\n");
                goto cleanup;
        }
    }

    if (!AvibeEditorInit())
    {
        struct EasyStruct errorRequest =
        {
            sizeof(struct EasyStruct),
            0,
            "Avibe Coder",
            "TextEditor.mcc konnte nicht geladen werden.",
            "OK",
            NULL,
            NULL
        };

        AVIBE_LOG("FEHLER: TextEditor.mcc konnte nicht geladen werden\n");
        EasyRequestArgs(NULL, &errorRequest, NULL, NULL);
        goto cleanup;
    }
    AVIBE_LOG("TextEditor.mcc bereit\n");

    if (!AvibeDebounceOpen(&lineNumberDebounce))
    {
        struct EasyStruct errorRequest =
        {
            sizeof(struct EasyStruct),
            0,
            "Avibe Coder",
            "timer.device konnte nicht geoeffnet werden.",
            "OK",
            NULL,
            NULL
        };

        AVIBE_LOG("FEHLER: timer.device konnte nicht geoeffnet werden\n");
        EasyRequestArgs(NULL, &errorRequest, NULL, NULL);
        goto cleanup;
    }

    /* Menueleiste als eigenstaendige Komponente erstellen. */
    menustrip = AvibeCreateMenuStrip();
    if (menustrip == NULL)
    {
        AVIBE_LOG("FEHLER: Menueleiste konnte nicht erstellt werden\\n");
        goto cleanup;
    }

    /* Editor-Grundlayout erstellen. */
    layout = AvibeCreateEditorLayout(&editor, &lineNumbers, &statusText);
    if (layout == NULL)
    {
        AVIBE_LOG("FEHLER: Editor-Layout konnte nicht erstellt werden\n");
        goto cleanup;
    }

    /* Hauptfenster ueber die Fensterkomponente erstellen. */
    wnd = AvibeCreateEditorWindow(layout);
    if (wnd == NULL)
    {
        AVIBE_LOG("FEHLER: Hauptfenster konnte nicht erstellt werden\\n");
        goto cleanup;
    }

    searchWnd = AvibeCreateSearchWindow(&findString, &replaceString,
                                        &caseSensitive, &searchMode,
                                        &backwards, &wrap, &findButton,
                                        &replaceButton, &closeSearchButton);
    if (searchWnd == NULL)
    {
        AVIBE_LOG("FEHLER: Suchen/Ersetzen-Fenster konnte nicht erstellt werden\n");
        goto cleanup;
    }

    /* MUI-Oberflaeche erstellen. */
    app = ApplicationObject,
        MUIA_Application_Title, "Avibe Coder",
        MUIA_Application_Version, AVIBE_VER_STRING,
        MUIA_Application_Author, AVIBE_AUTHOR,
        MUIA_Application_Copyright, AVIBE_COPYRIGHT,
        MUIA_Application_Description, AVIBE_DESCRIPTION,
        MUIA_Application_UsedClasses, usedClasses,
        MUIA_Application_Menustrip, menustrip,
        SubWindow, wnd,
        SubWindow, searchWnd,
    End;

    if (app == NULL || wnd == NULL)
    {
        AVIBE_LOG("FEHLER: MUI-Objekte konnten nicht erstellt werden\n");
        goto cleanup;
    }
    documentContext.app = app;
    documentContext.parentWindow = wnd;
    documentContext.editor = editor;
    documentContext.lineNumbers = lineNumbers;
    AvibeSearchInit(&searchState, app, wnd, editor, findString, replaceString,
                    caseSensitive, searchMode, backwards, wrap);
    AVIBE_LOG("MUI-Anwendung und Editor-Layout erstellt\n");

    /* Aboutbox ist optional: fehlt Aboutbox.mcc, startet das Programm trotzdem. */
    aboutWnd = AvibeCreateAboutWindow();
    if (aboutWnd != NULL)
    {
        IDoMethod(app, OM_ADDMEMBER, aboutWnd);
        IDoMethod(aboutWnd, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
                  aboutWnd, 3, MUIM_Set, MUIA_Window_Open, FALSE);
    }
    else
        AVIBE_LOG("HINWEIS: Aboutbox.mcc nicht verfuegbar\n");

    {
        Object *newItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_NEW);
        Object *openItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_OPEN);
        saveItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_SAVE);
        saveAsItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_SAVE_AS);
        quitItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_QUIT);
        undoItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_UNDO);
        redoItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_REDO);
        cutItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_CUT);
        copyItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_COPY);
        Object *pasteItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_PASTE);
        Object *selectAllItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_SELECT_ALL);
        Object *searchItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_SEARCH);
        Object *searchNextItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_SEARCH_NEXT);
        Object *replaceItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_REPLACE);
        lineNumbersMenuItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_TOGGLE_LINE_NUMBERS);
        Object *aboutItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_ABOUT);

        if (newItem == NULL || openItem == NULL ||
            saveItem == NULL || saveAsItem == NULL ||
            quitItem == NULL || undoItem == NULL ||
            redoItem == NULL || cutItem == NULL || copyItem == NULL ||
            pasteItem == NULL || selectAllItem == NULL ||
            searchItem == NULL || searchNextItem == NULL ||
            replaceItem == NULL || lineNumbersMenuItem == NULL ||
            aboutItem == NULL)
        {
            AVIBE_LOG("FEHLER: Menueeintraege nicht verfuegbar\n");
            goto cleanup;
        }

        IDoMethod(newItem, MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
                  app, 2, MUIM_Application_ReturnID, AVIBE_MENU_NEW);
        IDoMethod(openItem, MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
                  app, 2, MUIM_Application_ReturnID, AVIBE_MENU_OPEN);
        IDoMethod(saveItem, MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
                  app, 2, MUIM_Application_ReturnID, AVIBE_MENU_SAVE);
        IDoMethod(saveAsItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_SAVE_AS);
        IDoMethod(quitItem, MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
                  app, 2, MUIM_Application_ReturnID,
                  MUIV_Application_ReturnID_Quit);
        IDoMethod(undoItem, MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
                  editor, 2, MUIM_TextEditor_ARexxCmd, "Undo");
        IDoMethod(redoItem, MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
                  editor, 2, MUIM_TextEditor_ARexxCmd, "Redo");
        IDoMethod(cutItem, MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
                  editor, 2, MUIM_TextEditor_ARexxCmd, "Cut");
        IDoMethod(copyItem, MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
                  editor, 2, MUIM_TextEditor_ARexxCmd, "Copy");
        IDoMethod(pasteItem, MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
                  editor, 2, MUIM_TextEditor_ARexxCmd, "Paste");
        IDoMethod(selectAllItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, editor, 5, MUIM_TextEditor_MarkText,
                  0, 0, 0, MUIV_TextEditor_MarkText_All);
        IDoMethod(searchItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_SEARCH);
        IDoMethod(searchNextItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_SEARCH_NEXT);
        IDoMethod(replaceItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_REPLACE);
        IDoMethod(aboutItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_ABOUT);
        IDoMethod(findButton, MUIM_Notify, MUIA_Pressed, FALSE,
                  app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_SEARCH_ACTION);
        IDoMethod(replaceButton, MUIM_Notify, MUIA_Pressed, FALSE,
                  app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_REPLACE_ACTION);
        IDoMethod(closeSearchButton, MUIM_Notify, MUIA_Pressed, FALSE,
                  app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_CLOSE_SEARCH);
        IDoMethod(searchWnd, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
                  app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_CLOSE_SEARCH);
        IDoMethod(lineNumbersMenuItem, MUIM_Notify,
                  MUIA_Menuitem_Checked, MUIV_EveryTime,
                  app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_TOGGLE_LINE_NUMBERS);
        IDoMethod(editor, MUIM_Notify, MUIA_TextEditor_Prop_First,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_SCROLL_LINE_NUMBERS);
        IDoMethod(editor, MUIM_Notify, MUIA_TextEditor_ContentsChanged,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_EDITOR_CHANGED);
    }

    /* Fenster schliessen beendet die Anwendung. */
    IDoMethod(wnd, MUIM_Notify,
        MUIA_Window_CloseRequest, TRUE,
        (APTR)app, 2,
        MUIM_Application_ReturnID,
        MUIV_Application_ReturnID_Quit);

    SetAttrs(wnd, MUIA_Window_Open, TRUE, TAG_DONE);

#ifdef AVIBE_DEV
    AvibeLogMinMax("Layout Min/Def/Max nach Oeffnen: ", layout);

    {
        struct Window *muiWindow = NULL;

        if (GetAttr(MUIA_Window_Window, wnd,
                    (ULONG *)(void *)&muiWindow) && muiWindow != NULL)
        {
            AvibeLogWindowSize(muiWindow);
            AvibeLogMuiContentSize(wnd);
        }
        else
            AVIBE_LOG("FEHLER: Intuition-Fenster nach Oeffnen nicht abrufbar\n");
    }
#endif

    result = 0;

    while (running)
    {
        LONG returnID;

        if (hasPendingReturnID)
        {
            returnID = pendingReturnID;
            hasPendingReturnID = FALSE;
        }
        else
            returnID = (LONG)IDoMethod(app, MUIM_Application_NewInput,
                                       (APTR)&sigs);

        switch (returnID)
        {
            case AVIBE_MENU_NEW:
                AvibeSearchReset(&searchState);
                AvibeDebounceCancel(&lineNumberDebounce);
                AvibeDocumentNew(&documentContext, &documentPath);
                AvibeUiUpdateWindowTitle(wnd, documentPath,
                                       AvibeEditorIsChanged(editor));
                AvibeUiUpdateStatusLine(statusText, editor,
                                      AvibeEditorIsChanged(editor),
                                        AvibeDocumentLineEndingName());
                break;

            case AVIBE_MENU_OPEN:
                AvibeSearchReset(&searchState);
                AvibeDebounceCancel(&lineNumberDebounce);
                AvibeDocumentOpen(&documentContext, &documentPath);
                AvibeUiUpdateWindowTitle(wnd, documentPath,
                                       AvibeEditorIsChanged(editor));
                AvibeUiUpdateStatusLine(statusText, editor,
                                      AvibeEditorIsChanged(editor),
                                        AvibeDocumentLineEndingName());
                AvibeDrainAfterDialog(app, AVIBE_MENU_OPEN, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;

            case AVIBE_MENU_SAVE:
                (void)AvibeDocumentSave(&documentContext, &documentPath,
                                        FALSE);
                AvibeUiUpdateWindowTitle(wnd, documentPath,
                                       AvibeEditorIsChanged(editor));
                AvibeUiUpdateStatusLine(statusText, editor,
                                      AvibeEditorIsChanged(editor),
                                        AvibeDocumentLineEndingName());
                AvibeDrainAfterDialog(app, AVIBE_MENU_SAVE, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;

            case AVIBE_MENU_SAVE_AS:
                (void)AvibeDocumentSave(&documentContext, &documentPath,
                                        TRUE);
                AvibeUiUpdateWindowTitle(wnd, documentPath,
                                       AvibeEditorIsChanged(editor));
                AvibeUiUpdateStatusLine(statusText, editor,
                                      AvibeEditorIsChanged(editor),
                                        AvibeDocumentLineEndingName());
                AvibeDrainAfterDialog(app, AVIBE_MENU_SAVE_AS, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;

            case AVIBE_MENU_ABOUT:
                if (aboutWnd != NULL)
                {
                    set(aboutWnd, MUIA_Window_Open, TRUE);
                    IDoMethod(aboutWnd, MUIM_Window_ToFront);
                }
                else
                    AvibeUiShowMessage(app, wnd, "Ueber Avibe Coder",
                                     "Die Klasse Aboutbox.mcc ist nicht "
                                     "installiert.");
                break;

            case AVIBE_MENU_SEARCH:
            case AVIBE_MENU_REPLACE:
                set(searchWnd, MUIA_Window_ActiveObject, findString);
                set(searchWnd, MUIA_Window_Open, TRUE);
                break;

            case AVIBE_MENU_SEARCH_NEXT:
                AvibeSearchNext(&searchState);
                break;

            case AVIBE_MENU_SEARCH_ACTION:
                AvibeSearchAction(&searchState);
                break;

            case AVIBE_MENU_REPLACE_ACTION:
                AvibeSearchReplace(&searchState);
                break;

            case AVIBE_MENU_CLOSE_SEARCH:
                set(searchWnd, MUIA_Window_Open, FALSE);
                break;

            case AVIBE_MENU_EDITOR_CHANGED:
                AvibeSearchReset(&searchState);
                AvibeEditorMarkLineCountDirty();
                {
                    ULONG visible = FALSE;

                    get(lineNumbers, MUIA_ShowMe, &visible);
                    if (visible)
                        AvibeDebounceRestart(&lineNumberDebounce,
                                             AVIBE_LINE_NUMBER_DEBOUNCE_US);
                }
                {
                    AvibeUiUpdateWindowTitle(wnd, documentPath,
                                             AvibeEditorIsChanged(editor));
                }
                break;

            case AVIBE_MENU_TOGGLE_LINE_NUMBERS:
            {
                ULONG checked = FALSE;

                get(lineNumbersMenuItem, MUIA_Menuitem_Checked, &checked);
                if (checked && !AvibeEditorUpdateLineNumbers(editor, lineNumbers))
                {
                    set(lineNumbersMenuItem, MUIA_Menuitem_Checked, FALSE);
                    AvibeUiShowMessage(app, wnd, "Zeilennummern",
                                     "Die Zeilennummern konnten nicht angezeigt werden.");
                }
                else
                {
                    if (!checked)
                        AvibeDebounceCancel(&lineNumberDebounce);
                    set(lineNumbers, MUIA_ShowMe, checked);
                    if (checked &&
                        !AvibeEditorScrollLineNumbers(editor, lineNumbers))
                    {
                        set(lineNumbers, MUIA_ShowMe, FALSE);
                        set(lineNumbersMenuItem, MUIA_Menuitem_Checked, FALSE);
                        AvibeUiShowMessage(app, wnd, "Zeilennummern",
                                         "Die sichtbaren Zeilennummern konnten "
                                         "nicht aktualisiert werden.");
                    }
                }
                break;
            }

            case AVIBE_MENU_REFRESH_LINE_NUMBERS:
            {
                ULONG visible = FALSE;

                get(lineNumbers, MUIA_ShowMe, &visible);
                if (visible && !AvibeEditorUpdateLineNumbers(editor, lineNumbers))
                    AvibeUiShowMessage(app, wnd, "Zeilennummern",
                                     "Die Zeilennummern konnten nicht aktualisiert werden.");
                break;
            }

            case AVIBE_MENU_SCROLL_LINE_NUMBERS:
            {
                ULONG visible = FALSE;

                get(lineNumbers, MUIA_ShowMe, &visible);
                if (visible)
                {
#ifdef AVIBE_DEV
                    ULONG firstOffset = 0;
                    ULONG lineHeight = 0;
                    ULONG firstLine = 0;

                    get(editor, MUIA_TextEditor_Prop_First, &firstOffset);
                    get(editor, MUIA_TextEditor_Prop_DeltaFactor, &lineHeight);
                    if (lineHeight != 0)
                        firstLine = firstOffset / lineHeight;
                    AvibeLogEvent("Zeilenleiste Pixeloffset", firstOffset);
                    AvibeLogEvent("Zeilenleiste Zeilenhoehe", lineHeight);
                    AvibeLogEvent("Zeilenleiste erste Zeile (0-basiert)",
                                  firstLine);
#endif
                    if (!AvibeEditorScrollLineNumbers(editor, lineNumbers))
                        AvibeUiShowMessage(
                            app, wnd, "Zeilennummern",
                            "Die sichtbaren Zeilennummern konnten "
                            "nicht aktualisiert werden.");
                }
                break;
            }

            case MUIV_Application_ReturnID_Quit:
                if (AvibeDocumentConfirmQuit(&documentContext, &documentPath))
                    running = FALSE;
                break;

            default:
                break;
        }

        /* Nummernstreifen nach jedem Durchlauf mit dem Editor abgleichen. */
        if (running && lineNumbers != NULL)
        {
            ULONG gutterVisible = FALSE;

            get(lineNumbers, MUIA_ShowMe, &gutterVisible);
            if (gutterVisible)
                (void)AvibeEditorSyncLineNumbers(editor, lineNumbers);
        }

        /*
         * Statuszeile ebenfalls hier abgleichen: MUIA_TextEditor_CursorX und
         * CursorY loesen laut Autodoc keine Benachrichtigung aus, ein Abgleich
         * pro Schleifendurchlauf ist daher der nur verlaessliche Weg.
         */
        if (running && statusText != NULL)
            AvibeUiUpdateStatusLine(statusText, editor,
                                  AvibeEditorIsChanged(editor),
                                        AvibeDocumentLineEndingName());

        if (sigs != 0 && !hasPendingReturnID)
        {
            sigs = Wait(sigs | AvibeDebounceSignalMask(&lineNumberDebounce) |
                        SIGBREAKF_CTRL_C);

            if (AvibeDebounceElapsed(&lineNumberDebounce, sigs))
            {
                ULONG gutterVisible = FALSE;

                get(lineNumbers, MUIA_ShowMe, &gutterVisible);
                if (gutterVisible &&
                    !AvibeEditorUpdateLineNumbers(editor, lineNumbers))
                    AvibeUiShowMessage(
                        app, wnd, "Zeilennummern",
                        "Die Zeilenzahl oder sichtbaren Zeilennummern konnten "
                        "nicht aktualisiert werden.");
            }

            if (sigs & SIGBREAKF_CTRL_C)
            {
                if (AvibeDocumentConfirmQuit(&documentContext, &documentPath))
                    running = FALSE;
            }
        }
    }

cleanup:
    AVIBE_LOG("Aufraeumen beginnt\n");
    AvibeDebounceClose(&lineNumberDebounce);
    if (documentPath != NULL)
        FreeVec(documentPath);
    if (app != NULL)
    {
        MUI_DisposeObject(app);
    }
    else
    {
        if (searchWnd != NULL)
            MUI_DisposeObject(searchWnd);
        if (wnd != NULL)
            MUI_DisposeObject(wnd);
        else if (layout != NULL)
            MUI_DisposeObject(layout);

        if (menustrip != NULL)
            MUI_DisposeObject(menustrip);
    }

    if (!AvibeEditorShutdown())
    {
        AVIBE_LOG("FEHLER: TextEditor.mcc-Klasse konnte nicht freigegeben werden\n");
        result = 20;
    }

    AvibeSetupClose();

    AVIBE_LOG("Avibe Coder beendet\n");
#ifdef AVIBE_DEV
    AvibeLogClose();
#endif
    return result;
}
