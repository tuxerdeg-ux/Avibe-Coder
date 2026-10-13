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
#include <string.h>

#include "avibe_editor.h"
#include "avibe_file.h"
#include "avibe_menu.h"
#include "avibe_req.h"
#include "avibe_setup.h"
#include "avibe_version.h"
#include "avibe_windows.h"

/*
 * Haengt die Dezimaldarstellung einer Zahl an buffer+offset an und liefert den
 * neuen Offset. Wird von der Statuszeile und vom Debug-Protokoll benutzt.
 */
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

#ifdef AVIBE_DEV
static struct Library *DOSLogBase = NULL;
static struct DOSIFace *IDosLog = NULL;
static BPTR AvibeLogFile = 0;

static int AvibeLogOpen(void)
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

static void AvibeLog(const char *message, ULONG length)
{
    if (IDosLog != NULL && AvibeLogFile != 0)
        IDosLog->Write(AvibeLogFile, (APTR)message, length);
}

static void AvibeLogEvent(const char *event, ULONG value)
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

static void AvibeLogText(const char *event, const char *text)
{
    ULONG length = 0;

    while (event[length] != '\0')
        ++length;
    AvibeLog(event, length);

    if (text != NULL)
    {
        ULONG textLength = 0;

        while (text[textLength] != '\0')
            ++textLength;
        AvibeLog(text, textLength);
    }

    AvibeLog("\n", 1);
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

#define AVIBE_LOG(message) \
    AvibeLog((message), sizeof(message) - 1)

static void AvibeLogClose(void)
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
#else
#define AVIBE_LOG(message) ((void)0)
#define AvibeLogEvent(event, value) ((void)0)
#define AvibeLogText(event, text) ((void)0)
#endif

static void AvibeShowMessage(Object *app, Object *wnd,
                             CONST_STRPTR title, CONST_STRPTR message)
{
    MUI_Request(app, wnd, 0, title, "OK", "%s", message);
}

static void AvibeShowFileError(Object *app, Object *wnd,
                               CONST_STRPTR action, CONST_STRPTR path,
                               LONG dosError)
{
    MUI_Request(app, wnd, 0, "Dateifehler", "OK",
                "%s\n%s\nDOS-Fehler: %ld", action, path, dosError);
}

struct AvibeFileSelector
{
    Object *app;
    Object *parentWindow;
};

#define AVIBE_SEARCH_WRAP_FLAG (1UL << 31)

static ULONG AvibeGetSearchSettings(Object *caseSensitive, Object *searchMode,
                                   Object *backwards, Object *wrap)
{
    ULONG settings = 0;
    ULONG selected = FALSE;
    ULONG mode = 0;

    get(caseSensitive, MUIA_Selected, &selected);
    if (selected)
        settings |= MUIF_TextEditor_Search_CaseSensitive;

    get(searchMode, MUIA_Radio_Active, &mode);
    if (mode == 1)
        settings |= MUIF_TextEditor_Search_DOSPattern;

    get(backwards, MUIA_Selected, &selected);
    if (selected)
        settings |= MUIF_TextEditor_Search_Backwards;

    get(wrap, MUIA_Selected, &selected);
    if (selected)
        settings |= AVIBE_SEARCH_WRAP_FLAG;

    return settings;
}

static BOOL AvibeSearchText(Object *app, Object *wnd, Object *editor,
                           Object *findString, Object *caseSensitive,
                           Object *searchMode, Object *backwards,
                           Object *wrap, BOOL next, BOOL showNotFound,
                           ULONG *usedFlags)
{
    STRPTR searchText = NULL;
    ULONG settings;
    ULONG flags;
    BOOL reverse;
    BOOL shouldWrap;
    BOOL found;

    get(findString, MUIA_String_Contents, &searchText);
    if (searchText == NULL || searchText[0] == '\0')
    {
        if (showNotFound)
            AvibeShowMessage(app, wnd, "Suchen", "Bitte einen Suchtext eingeben.");
        return FALSE;
    }

    settings = AvibeGetSearchSettings(caseSensitive, searchMode, backwards,
                                      wrap);
    flags = settings & ~AVIBE_SEARCH_WRAP_FLAG;
    reverse = (flags & MUIF_TextEditor_Search_Backwards) != 0;
    shouldWrap = (settings & AVIBE_SEARCH_WRAP_FLAG) != 0;
    if (next)
        flags |= MUIF_TextEditor_Search_Next;

    found = (BOOL)DoMethod(editor, MUIM_TextEditor_Search, searchText, flags);
    if (!found && shouldWrap)
    {
        if (reverse)
        {
            STRPTR text = AvibeEditorExportText(editor);

            if (text != NULL)
            {
                set(editor, MUIA_TextEditor_CursorIndex, strlen(text));
                FreeVec(text);
                flags &= ~(ULONG)MUIF_TextEditor_Search_Next;
                found = (BOOL)DoMethod(editor, MUIM_TextEditor_Search,
                                       searchText, flags);
            }
        }
        else
        {
            flags &= ~(ULONG)MUIF_TextEditor_Search_Next;
            flags |= MUIF_TextEditor_Search_FromTop;
            found = (BOOL)DoMethod(editor, MUIM_TextEditor_Search,
                                   searchText, flags);
        }
    }

    if (usedFlags != NULL)
        *usedFlags = settings;
    if (!found && showNotFound)
        AvibeShowMessage(app, wnd, "Suchen", "Der Suchtext wurde nicht gefunden.");

    return found;
}

static BOOL AvibeChooseFile(struct AvibeFileSelector *selector,
                            BOOL save,
                            CONST_STRPTR initialPath, STRPTR *selectedPath)
{
    BOOL accepted;

    if (save)
        AVIBE_LOG("Dateiauswahl: MUI/ASL-Speichern-Requester wird geoeffnet\n");
    else
        AVIBE_LOG("Dateiauswahl: MUI/ASL-Oeffnen-Requester wird geoeffnet\n");

    accepted = AvibeRequestFile(selector->app, selector->parentWindow, save,
                                initialPath, selectedPath);
    if (accepted)
    {
        AVIBE_LOG("Dateiauswahl: MUI/ASL-Requester bestaetigt\n");
        AvibeLogText("Dateiauswahl: gewaehlter Pfad: ", *selectedPath);
    }
    else
        AVIBE_LOG("Dateiauswahl: MUI/ASL-Requester abgebrochen\n");
    return accepted;
}

/*
 * Das Dokument speichern. Ist noch kein Pfad bekannt oder wird forceDialog
 * verlangt ("Speichern unter..."), wird vorher der Dateidialog angezeigt.
 * Liefert TRUE, wenn das Dokument geschrieben wurde.
 */
static BOOL AvibeSaveDocument(struct AvibeFileSelector *selector,
                              Object *editor, STRPTR *documentPath,
                              BOOL forceDialog)
{
    STRPTR selectedPath = NULL;
    STRPTR replacedPath = NULL;
    CONST_STRPTR targetPath = *documentPath;
    STRPTR text;
    LONG dosError = 0;
    BOOL usingNewPath = FALSE;

    if (targetPath == NULL || forceDialog)
    {
        if (!AvibeChooseFile(selector, TRUE, *documentPath, &selectedPath))
            return FALSE;
        targetPath = selectedPath;
        usingNewPath = TRUE;
    }

    text = AvibeEditorExportText(editor);
    if (text == NULL)
    {
        AvibeShowMessage(selector->app, selector->parentWindow,
                         "Datei speichern",
                         "Der Dokumenttext konnte nicht exportiert werden.");
        if (selectedPath != NULL)
            FreeVec(selectedPath);
        return FALSE;
    }

    if (!AvibeFileWrite(targetPath, text, &dosError))
    {
        AvibeShowFileError(selector->app, selector->parentWindow,
                           "Die Datei konnte nicht gespeichert werden.",
                           targetPath, dosError);
        FreeVec(text);
        if (selectedPath != NULL)
            FreeVec(selectedPath);
        return FALSE;
    }
    FreeVec(text);
    AVIBE_LOG("Datei: Schreiben erfolgreich\n");

    /*
     * Der neue Pfad wird erst nach dem erfolgreichen Schreiben uebernommen,
     * damit ein Fehlschlag den zuletzt gueltigen Dokumentpfad erhaelt.
     */
    if (usingNewPath)
    {
        replacedPath = *documentPath;
        *documentPath = selectedPath;
    }
    AvibeEditorMarkSaved(editor);
    if (replacedPath != NULL)
        FreeVec(replacedPath);
    return TRUE;
}

static BOOL AvibeConfirmReplace(struct AvibeFileSelector *selector,
                                Object *editor,
                                STRPTR *documentPath)
{
    LONG choice;
    BOOL changed;

    AVIBE_LOG("Dokumentwechsel: Aenderungsstatus wird abgefragt\n");
    changed = AvibeEditorIsChanged(editor);
    AVIBE_LOG("Dokumentwechsel: Aenderungsstatus abgefragt\n");
    if (!changed)
    {
        AVIBE_LOG("Dokumentwechsel: keine ungespeicherten Aenderungen\n");
        return TRUE;
    }

    AVIBE_LOG("Dokumentwechsel: Nachfrage wird angezeigt\n");
    choice = MUI_Request(selector->app, selector->parentWindow, 0,
                         "Ungespeicherte Aenderungen",
                         "_Speichern|_Verwerfen|*_Abbrechen",
                         "Das Dokument wurde geaendert.\n"
                         "Sollen die Aenderungen gespeichert werden?");
    AvibeLogEvent("Dokumentwechsel: MUI-Antwort", (ULONG)choice);
    if (choice == 1)
        return AvibeSaveDocument(selector, editor, documentPath, FALSE);

    return choice == 2;
}

/*
 * Abfrage beim Beenden des Programms:
 * - Dokument geaendert: "Speichern?" Ja -> Speichern (bei neuem Dokument mit
 *   Dateidialog), danach Beenden-Nachfrage; Nein -> Beenden-Nachfrage;
 *   Abbrechen bleibt.
 * - Dokument unveraendert: Beenden-Nachfrage.
 * Liefert TRUE, wenn das Programm beendet werden soll.
 */
static BOOL AvibeConfirmQuit(struct AvibeFileSelector *selector,
                             Object *editor, STRPTR *documentPath)
{
    LONG choice;

    if (AvibeEditorIsChanged(editor))
    {
        AVIBE_LOG("Beenden: Dokument geaendert, Nachfrage wird angezeigt\n");
        choice = MUI_Request(selector->app, selector->parentWindow, 0,
                             "Ungespeicherte Aenderungen",
                             "_Ja|_Nein|*_Abbrechen",
                             "Das Dokument wurde geaendert.\n"
                             "Sollen die Aenderungen gespeichert werden?");
        AvibeLogEvent("Beenden: MUI-Antwort", (ULONG)choice);
        if (choice == 1)
        {
            /* Nach dem Speichern folgt ebenfalls die Beenden-Nachfrage. */
            if (!AvibeSaveDocument(selector, editor, documentPath, FALSE))
                return FALSE;
        }
        else if (choice != 2)
            return FALSE;
    }
    else
        AVIBE_LOG("Beenden: Dokument unveraendert\n");

    choice = MUI_Request(selector->app, selector->parentWindow, 0,
                         "Programm beenden", "_Beenden|*_Abbrechen",
                         "Soll Avibe Coder beendet werden?");
    AvibeLogEvent("Beenden: MUI-Antwort Beenden", (ULONG)choice);
    return choice == 1;
}

static void AvibeOpenDocument(struct AvibeFileSelector *selector,
                              Object *editor,
                              Object *lineNumbers, STRPTR *documentPath)
{
    STRPTR selectedPath = NULL;
    STRPTR contents = NULL;
    ULONG length = 0;
    LONG dosError = 0;

    if (!AvibeChooseFile(selector, FALSE, *documentPath, &selectedPath))
        return;

    AVIBE_LOG("Datei: Auswahl abgeschlossen; Dokumentwechsel wird geprueft\n");
    if (!AvibeConfirmReplace(selector, editor, documentPath))
    {
        AVIBE_LOG("Datei: Oeffnen nach Dokumentwechsel abgebrochen\n");
        FreeVec(selectedPath);
        return;
    }

    AVIBE_LOG("Datei: Dokumentwechsel bestaetigt; Lesevorgang folgt\n");
    AvibeLogText("Datei: Lesen beginnt: ", selectedPath);
    if (!AvibeFileRead(selectedPath, &contents, &length, &dosError))
    {
        AVIBE_LOG("Datei: Lesen fehlgeschlagen\n");
        AvibeShowFileError(selector->app, selector->parentWindow,
                           "Die Datei konnte nicht gelesen werden.",
                           selectedPath, dosError);
        FreeVec(selectedPath);
        return;
    }
    AVIBE_LOG("Datei: Lesen erfolgreich; Editor wird aktualisiert\n");
    AvibeLogEvent("Datei: Gelesene Byte", length);

    (void)length;
    if (!AvibeEditorSetText(editor, contents))
    {
        AvibeShowMessage(selector->app, selector->parentWindow,
                         "Datei oeffnen",
                         "Der Dokumenttext konnte nicht in den Editor geladen werden.");
        AvibeFileFree(contents);
        FreeVec(selectedPath);
        return;
    }

    AVIBE_LOG("Datei: Editorinhalt aktualisiert\n");
    AvibeFileFree(contents);
    {
        ULONG showLineNumbers = FALSE;

        get(lineNumbers, MUIA_ShowMe, &showLineNumbers);
        if (showLineNumbers &&
            !AvibeEditorUpdateLineNumbers(editor, lineNumbers))
            AvibeShowMessage(selector->app, selector->parentWindow,
                             "Zeilennummern",
                             "Die Zeilennummern konnten nicht aktualisiert werden.");
    }
    if (*documentPath != NULL)
        FreeVec(*documentPath);
    *documentPath = selectedPath;
}

static void AvibeNewDocument(struct AvibeFileSelector *selector,
                             Object *editor,
                             Object *lineNumbers, STRPTR *documentPath)
{
    if (!AvibeConfirmReplace(selector, editor, documentPath))
        return;

    if (!AvibeEditorSetText(editor, ""))
    {
        AvibeShowMessage(selector->app, selector->parentWindow,
                         "Neues Dokument",
                         "Der Editor konnte nicht geleert werden.");
        return;
    }
    {
        ULONG showLineNumbers = FALSE;

        get(lineNumbers, MUIA_ShowMe, &showLineNumbers);
        if (showLineNumbers &&
            !AvibeEditorUpdateLineNumbers(editor, lineNumbers))
            AvibeShowMessage(selector->app, selector->parentWindow,
                             "Zeilennummern",
                             "Die Zeilennummern konnten nicht aktualisiert werden.");
    }

    if (*documentPath != NULL)
    {
        FreeVec(*documentPath);
        *documentPath = NULL;
    }
}

int __oslibversion = 0;
int __nocommandline = 1;

/*
 * Dateiname ohne Verzeichnisanteil ermitteln. Der Rueckgabezeiger zeigt in den
 * uebergebenen Pfad; ohne Trennzeichen wird der Pfad unveraendert geliefert.
 */
static CONST_STRPTR AvibeFileNameOf(STRPTR path)
{
    ULONG index;
    ULONG start = 0;

    if (path == NULL)
        return "Unbenannt";

    for (index = 0; path[index] != '\0'; index++)
    {
        if (path[index] == ':' || path[index] == '/')
            start = index + 1;
    }

    return &path[start];
}

/*
 * Fenstertitel aus Dateiname und Aenderungszustand zusammensetzen, z. B.
 * "aufstellungMUI.txt * - Avibe Coder".
 */
static void AvibeUpdateWindowTitle(Object *wnd, STRPTR documentPath,
                                   BOOL changed)
{
    static char title[256];

    ULONG length = 0;
    CONST_STRPTR fileName = AvibeFileNameOf(documentPath);

    while (fileName[length] != '\0' && length < sizeof(title) - 32)
    {
        title[length] = fileName[length];
        ++length;
    }

    if (changed)
        title[length++] = ' ';
    title[length++] = (changed) ? '*' : '-';
    title[length++] = ' ';

    {
        static const char suffix[] = "Avibe Coder";
        ULONG index;

        for (index = 0; suffix[index] != '\0'; index++)
            title[length++] = suffix[index];
    }

    title[length] = '\0';
    set(wnd, MUIA_Window_Title, title);
}

/* Statuszeile mit Zeile, Spalte und Aenderungszustand aktualisieren. */
static void AvibeUpdateStatusLine(Object *status, Object *editor,
                                  BOOL changed)
{
    static char line[96];

    ULONG cursorX = 0;
    ULONG cursorY = 0;
    ULONG length = 0;
    static const char prefix[] = "Bereit  |  Zeile ";
    static const char modified[] = "  |  Geaendert";
    ULONG index;

    if (status == NULL || editor == NULL)
        return;

    get(editor, MUIA_TextEditor_CursorX, &cursorX);
    get(editor, MUIA_TextEditor_CursorY, &cursorY);

    for (index = 0; prefix[index] != '\0'; index++)
        line[length++] = prefix[index];
    length = AvibeAppendNumber(line, length, cursorY + 1);
    {
        static const char middle[] = "  |  Spalte ";
        ULONG middleIndex;

        for (middleIndex = 0; middle[middleIndex] != '\0'; middleIndex++)
            line[length++] = middle[middleIndex];
    }
    length = AvibeAppendNumber(line, length, cursorX + 1);

    /*
     * Der Aenderungszustand steht bewusst am Ende: "Bereit" beschreibt die
     * Arbeitsbereitschaft des Editors, nicht den Dokumentzustand.
     */
    if (changed)
    {
        for (index = 0; modified[index] != '\0'; index++)
            line[length++] = modified[index];
    }
    else
    {
        static const char saved[] = "  |  Unveraendert";
        ULONG savedIndex;

        for (savedIndex = 0; saved[savedIndex] != '\0'; savedIndex++)
            line[length++] = saved[savedIndex];
    }

    line[length] = '\0';
    set(status, MUIA_Text_Contents, line);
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
    struct AvibeFileSelector fileSelector = { 0 };
    BOOL searchMatchSelected = FALSE;
    ULONG lastMatchCursorPosition = 0;
    ULONG lastMatchSearchFlags = 0;
    char lastSearch[121] = "";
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
    fileSelector.app = app;
    fileSelector.parentWindow = wnd;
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
                  TRUE, app, 2, MUIM_Application_ReturnID,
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
                searchMatchSelected = FALSE;
                AvibeNewDocument(&fileSelector, editor, lineNumbers,
                                 &documentPath);
                AvibeUpdateWindowTitle(wnd, documentPath,
                                       AvibeEditorIsChanged(editor));
                AvibeUpdateStatusLine(statusText, editor,
                                      AvibeEditorIsChanged(editor));
                break;

            case AVIBE_MENU_OPEN:
                searchMatchSelected = FALSE;
                AvibeOpenDocument(&fileSelector, editor, lineNumbers,
                                  &documentPath);
                AvibeUpdateWindowTitle(wnd, documentPath,
                                       AvibeEditorIsChanged(editor));
                AvibeUpdateStatusLine(statusText, editor,
                                      AvibeEditorIsChanged(editor));
                returnID = (LONG)IDoMethod(app, MUIM_Application_NewInput,
                                            (APTR)&sigs);
                if (returnID == AVIBE_MENU_OPEN)
                    AVIBE_LOG("MUI: doppelter Oeffnen-Auftrag verworfen\n");
                else if (returnID != 0)
                {
                    pendingReturnID = returnID;
                    hasPendingReturnID = TRUE;
                }
                break;

            case AVIBE_MENU_SAVE:
                (void)AvibeSaveDocument(&fileSelector, editor, &documentPath,
                                        FALSE);
                AvibeUpdateWindowTitle(wnd, documentPath,
                                       AvibeEditorIsChanged(editor));
                AvibeUpdateStatusLine(statusText, editor,
                                      AvibeEditorIsChanged(editor));
                break;

            case AVIBE_MENU_SAVE_AS:
                (void)AvibeSaveDocument(&fileSelector, editor, &documentPath,
                                        TRUE);
                AvibeUpdateWindowTitle(wnd, documentPath,
                                       AvibeEditorIsChanged(editor));
                AvibeUpdateStatusLine(statusText, editor,
                                      AvibeEditorIsChanged(editor));
                break;

            case AVIBE_MENU_ABOUT:
                if (aboutWnd != NULL)
                {
                    set(aboutWnd, MUIA_Window_Open, TRUE);
                    IDoMethod(aboutWnd, MUIM_Window_ToFront);
                }
                else
                    AvibeShowMessage(app, wnd, "Ueber Avibe Coder",
                                     "Die Klasse Aboutbox.mcc ist nicht "
                                     "installiert.");
                break;

            case AVIBE_MENU_SEARCH:
            case AVIBE_MENU_REPLACE:
                set(searchWnd, MUIA_Window_ActiveObject, findString);
                set(searchWnd, MUIA_Window_Open, TRUE);
                break;

            case AVIBE_MENU_SEARCH_NEXT:
                searchMatchSelected = AvibeSearchText(
                    app, wnd, editor, findString, caseSensitive, searchMode,
                    backwards, wrap, TRUE, TRUE, &lastMatchSearchFlags);
                if (searchMatchSelected)
                {
                    STRPTR currentSearch = NULL;

                    get(findString, MUIA_String_Contents, &currentSearch);
                    strncpy(lastSearch, currentSearch, sizeof(lastSearch) - 1);
                    lastSearch[sizeof(lastSearch) - 1] = '\0';
                    get(editor, MUIA_TextEditor_CursorIndex,
                        &lastMatchCursorPosition);
                }
                break;

            case AVIBE_MENU_SEARCH_ACTION:
            {
                STRPTR currentSearch = NULL;
                ULONG settings = AvibeGetSearchSettings(
                    caseSensitive, searchMode, backwards, wrap);
                BOOL next;

                get(findString, MUIA_String_Contents, &currentSearch);
                next = searchMatchSelected && currentSearch != NULL &&
                       strcmp(lastSearch, currentSearch) == 0 &&
                       settings == lastMatchSearchFlags;
                searchMatchSelected = AvibeSearchText(
                    app, wnd, editor, findString, caseSensitive, searchMode,
                    backwards, wrap, next, TRUE, &lastMatchSearchFlags);
                if (searchMatchSelected)
                {
                    strncpy(lastSearch, currentSearch, sizeof(lastSearch) - 1);
                    lastSearch[sizeof(lastSearch) - 1] = '\0';
                    get(editor, MUIA_TextEditor_CursorIndex,
                        &lastMatchCursorPosition);
                }
                break;
            }

            case AVIBE_MENU_REPLACE_ACTION:
            {
                STRPTR currentSearch = NULL;
                STRPTR replacement = NULL;
                ULONG cursorPosition = 0;

                get(findString, MUIA_String_Contents, &currentSearch);
                get(replaceString, MUIA_String_Contents, &replacement);
                get(editor, MUIA_TextEditor_CursorIndex, &cursorPosition);
                if (currentSearch == NULL || currentSearch[0] == '\0')
                {
                    AvibeShowMessage(app, wnd, "Ersetzen",
                                     "Bitte einen Suchtext eingeben.");
                    break;
                }

                if (!searchMatchSelected ||
                    strcmp(lastSearch, currentSearch) != 0 ||
                    lastMatchSearchFlags != AvibeGetSearchSettings(
                        caseSensitive, searchMode, backwards, wrap) ||
                    cursorPosition != lastMatchCursorPosition)
                {
                    searchMatchSelected = AvibeSearchText(
                        app, wnd, editor, findString, caseSensitive,
                        searchMode, backwards, wrap, FALSE, TRUE,
                        &lastMatchSearchFlags);
                    if (!searchMatchSelected)
                        break;
                    strncpy(lastSearch, currentSearch, sizeof(lastSearch) - 1);
                    lastSearch[sizeof(lastSearch) - 1] = '\0';
                    get(editor, MUIA_TextEditor_CursorIndex,
                        &lastMatchCursorPosition);
                }

                if (!DoMethod(editor, MUIM_TextEditor_Replace,
                              replacement == NULL ? "" : replacement, 0))
                {
                    searchMatchSelected = FALSE;
                    AvibeShowMessage(app, wnd, "Ersetzen",
                                     "Der markierte Treffer konnte nicht ersetzt werden.");
                    break;
                }

                searchMatchSelected = AvibeSearchText(
                    app, wnd, editor, findString, caseSensitive, searchMode,
                    backwards, wrap, TRUE, FALSE, &lastMatchSearchFlags);
                if (searchMatchSelected)
                    get(editor, MUIA_TextEditor_CursorIndex,
                        &lastMatchCursorPosition);
                break;
            }

            case AVIBE_MENU_CLOSE_SEARCH:
                set(searchWnd, MUIA_Window_Open, FALSE);
                break;

            case AVIBE_MENU_EDITOR_CHANGED:
                searchMatchSelected = FALSE;
                if (!AvibeEditorRefreshLineCount(editor))
                {
                    AvibeShowMessage(app, wnd, "Zeilennummern",
                                     "Die Zeilenzahl konnte nicht ermittelt werden.");
                    break;
                }
                {
                    ULONG visible = FALSE;

                    get(lineNumbers, MUIA_ShowMe, &visible);
                    if (visible &&
                        !AvibeEditorUpdateLineNumbers(editor, lineNumbers))
                        AvibeShowMessage(
                            app, wnd, "Zeilennummern",
                            "Die Zeilennummern konnten nicht aktualisiert werden.");
                }
                {
                    BOOL changed = FALSE;

                    get(editor, MUIA_TextEditor_HasChanged, &changed);
                    AvibeUpdateWindowTitle(wnd, documentPath, changed);
                }
                break;

            case AVIBE_MENU_TOGGLE_LINE_NUMBERS:
            {
                ULONG checked = FALSE;

                get(lineNumbersMenuItem, MUIA_Menuitem_Checked, &checked);
                if (checked && !AvibeEditorUpdateLineNumbers(editor, lineNumbers))
                {
                    set(lineNumbersMenuItem, MUIA_Menuitem_Checked, FALSE);
                    AvibeShowMessage(app, wnd, "Zeilennummern",
                                     "Die Zeilennummern konnten nicht angezeigt werden.");
                }
                else
                {
                    set(lineNumbers, MUIA_ShowMe, checked);
                    if (checked &&
                        !AvibeEditorScrollLineNumbers(editor, lineNumbers))
                    {
                        set(lineNumbers, MUIA_ShowMe, FALSE);
                        set(lineNumbersMenuItem, MUIA_Menuitem_Checked, FALSE);
                        AvibeShowMessage(app, wnd, "Zeilennummern",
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
                    AvibeShowMessage(app, wnd, "Zeilennummern",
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
                        AvibeShowMessage(
                            app, wnd, "Zeilennummern",
                            "Die sichtbaren Zeilennummern konnten "
                            "nicht aktualisiert werden.");
                }
                break;
            }

            case MUIV_Application_ReturnID_Quit:
                if (AvibeConfirmQuit(&fileSelector, editor, &documentPath))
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
            AvibeUpdateStatusLine(statusText, editor,
                                  AvibeEditorIsChanged(editor));

        if (sigs != 0 && !hasPendingReturnID)
        {
            sigs = Wait(sigs | SIGBREAKF_CTRL_C);

            if (sigs & SIGBREAKF_CTRL_C)
            {
                if (AvibeConfirmQuit(&fileSelector, editor, &documentPath))
                    running = FALSE;
            }
        }
    }

cleanup:
    AVIBE_LOG("Aufraeumen beginnt\n");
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
