#define __USE_INLINE__
#include <exec/types.h>
#include <exec/exec.h>
#include <exec/exectags.h>
#include <intuition/intuition.h>
#include <intuition/iobsolete.h>
#include <libraries/mui.h>
#include <mui/AvibeEditor_mcc.h>

#ifdef AVIBE_DEV
#include <dos/dos.h>
#include <interfaces/dos.h>
#endif

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include "avibe_document.h"
#include "avibe_check.h"
#include "avibe_editor.h"
#include "avibe_editcmd.h"
#include "avibe_req.h"
#include "avibe_file.h"
#include "avibe_gotowin.h"
#include "avibe_recent.h"
#include "avibe_projset.h"
#include "avibe_lookup.h"
#include "avibe_help.h"
#include "avibe_drop.h"
#include "avibe_findall.h"
#include "avibe_symlist.h"
#include "avibe_project.h"
#include "avibe_prefs.h"
#include <stdio.h>
#include <string.h>

#include "avibe_autosave.h"
#include "avibe_syntax.h"
#include "avibe_log.h"
#include "avibe_menu.h"
#include "avibe_nav.h"
#include "avibe_shell.h"
#include "avibe_ui_state.h"
#include "avibe_setup.h"
#include "avibe_version.h"
#include "avibe_wizard.h"
#include "avibe_treeops.h"
#include "avibe_import.h"
#include "avibe_build.h"
#include "avibe_projectgen.h"
#include "avibe_windows.h"
#include "avibe_toolbar.h"
#include "avibe_workspace.h"
#include "avibe_locale.h"
#include "avibe_msg.h"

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

    /*
     * Das Log des vorigen Starts bleibt als ".old" erhalten: Stuerzt das
     * Programm ab und der Tester startet es erneut, waere sonst der Hinweis
     * auf die Ursache ueberschrieben. Fehlt das alte Log, schlaegt Rename()
     * harmlos fehl.
     */
    (void)IDosLog->Delete(AVIBE_LOG_PATH ".old");
    (void)IDosLog->Rename(AVIBE_LOG_PATH, AVIBE_LOG_PATH ".old");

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

/*
 * Bauen oder Aufraeumen: Dokumente sichern, bei vom Assistenten angelegten
 * Projekten das Makefile erneuern und den Make-Befehl im Reiter "Build"
 * starten.
 */
static void AvibeStartBuild(struct AvibeBuild *build,
                            struct AvibeProject *project,
                            struct AvibeWorkspace *ws, Object *app,
                            Object *wnd, Object *bottomPages, BOOL clean)
{
    char command[AVIBE_PROJECT_MAKELEN + 16];
    const char *base;

    if (project->dir[0] == '\0')
    {
        AvibeUiShowMessage(app, wnd, MSG(MSG_BUILD),
                           MSG(MSG_NO_PROJECT_IS_OPEN));
        return;
    }
    if (AvibeBuildIsRunning(build))
        return;

    AvibeWorkspaceSaveAll(ws);
    if (project->info.type[0] != '\0')
        AvibeProjectWriteMakefile(project->dir, &project->info);

    base = project->info.make[0] != '\0' ? project->info.make : "make";
    snprintf(command, sizeof(command), clean ? "%s clean" : "%s", base);

    if (bottomPages != NULL)
        set(bottomPages, MUIA_Group_ActivePage, 4);
    AvibeBuildStart(build, project->dir, command,
                    clean ? MSG(MSG_CLEAN) : MSG(MSG_BUILD), AvibePrefsShellPath());
}

/*
 * Gebautes Programm des Projekts starten. Die Ausgabe (auch stderr) steht im
 * Reiter Build; Stopp sendet Ctrl-C. Gebaut wird dabei nicht: fehlt das
 * Programm, kommt ein Hinweis.
 */
static void AvibeStartProgram(struct AvibeBuild *build,
                              struct AvibeProject *project, Object *app,
                              Object *wnd, Object *bottomPages, BOOL debug)
{
    char path[AVIBE_PROJECT_PATHLEN];
    char command[AVIBE_PROJECT_PATHLEN + 4];

    if (project->dir[0] == '\0')
    {
        AvibeUiShowMessage(app, wnd, MSG(MSG_RUN),
                           MSG(MSG_NO_PROJECT_IS_OPEN));
        return;
    }
    if (AvibeBuildIsRunning(build))
        return;

    if (!AvibeGenProgramPath(&project->info, project->dir, path, sizeof(path)))
    {
        AvibeUiShowMessage(app, wnd, MSG(MSG_RUN),
                           MSG(MSG_THIS_PROJECT_HAS_NO_RUNNABLE));
        return;
    }
    if (!AvibeProjectFileExists(path))
    {
        char text[AVIBE_PROJECT_PATHLEN + 256];

        snprintf(text, sizeof(text),
                 MSG(MSG_THE_PROGRAM_S_DOES_NOT), path);
        AvibeUiShowMessage(app, wnd, MSG(MSG_RUN), text);
        return;
    }

    if (debug)
    {
        /* gdb im Stapelbetrieb: Programm starten, bei einem Absturz die
           Rueckverfolgung und die Register ausgeben. Name des Debuggers:
           ENV:AvibeGdb (Standard "gdb"). */
        char gdb[64];
        char debugCommand[AVIBE_PROJECT_PATHLEN + 160];

        if (!AvibeFileGetVar("AvibeGdb", gdb, sizeof(gdb)) || gdb[0] == '\0')
            snprintf(gdb, sizeof(gdb), "gdb");
        snprintf(debugCommand, sizeof(debugCommand),
                 "%s -batch -ex run -ex bt -ex \"info registers\" --args \"%s\"",
                 gdb, path);
        if (bottomPages != NULL)
            set(bottomPages, MUIA_Group_ActivePage, 4);
        AvibeBuildStartProgram(build, project->dir, debugCommand,
                               AvibePrefsShellPath());
        return;
    }

    snprintf(command, sizeof(command), "\"%s\"", path);
    if (bottomPages != NULL)
        set(bottomPages, MUIA_Group_ActivePage, 4);
    AvibeBuildStartProgram(build, project->dir, command, AvibePrefsShellPath());
}

/*
 * Neue Einstellungen an alle Editoren geben. Der Editor liest sie beim
 * Einrichten (Fenster oeffnen): das Hauptfenster wird deshalb kurz geschlossen
 * und wieder geoeffnet. Text, Cursor und Faltung bleiben dabei erhalten.
 */
static void AvibeApplyPrefs(struct AvibeWorkspace *ws, struct AvibeShell *shellRef,
                            Object *window)
{
    const struct AvibeEditorSettings *settings = AvibePrefsEditorSettings();
    const struct AvibeEditorSettings *shellSettings = AvibePrefsShellSettings();
    ULONG index;

    for (index = 0; index < ws->count; index++)
    {
        if (ws->docs[index] != NULL && ws->docs[index]->editor != NULL)
            set(ws->docs[index]->editor, MUIA_AvibeEditor_Settings,
                (ULONG)settings);
    }
    if (shellRef->output != NULL)
        set(shellRef->output, MUIA_AvibeEditor_Settings, (ULONG)shellSettings);

    set(window, MUIA_Window_Open, FALSE);
    set(window, MUIA_Window_Open, TRUE);
    if (AvibeWorkspaceActiveEditor(ws) != NULL)
        set(window, MUIA_Window_ActiveObject, AvibeWorkspaceActiveEditor(ws));
}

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
        "AvibeEditor.mcc",
        "NList.mcc",
        "NListview.mcc",
        "NListtree.mcc",
        NULL
    };
    Object *app = NULL;
    Object *wnd = NULL;
    Object *aboutWnd = NULL;
    Object *menustrip = NULL;
    Object *layout = NULL;
    Object *toolbar = NULL;     /* Werkzeugleiste (Scrollgroup) */
    Object *toolbarBar = NULL;  /* TheBar-Objekt darin */
    Object *tabsGroup = NULL;
    Object *pageGroup = NULL;
    Object *editor = NULL; /* Editor des aktiven Dokuments */
    Object *lineNumbersMenuItem = NULL;
    Object *whitespaceMenuItem = NULL;
    Object *languageItems[AVIBE_MENU_LANG_COUNT] = { NULL };
    ULONG shownLanguage = 0xFFFFFFFFUL;   /* zuletzt im Menue angezeigte Wahl */
    Object *statusText = NULL;
    Object *saveItem = NULL;
    Object *saveAsItem = NULL;
    Object *quitItem = NULL;
    Object *undoItem = NULL;
    Object *redoItem = NULL;
    Object *cutItem = NULL;
    Object *copyItem = NULL;
    struct AvibeWorkspace workspace = { 0 };
    struct AvibeShell shell = { 0 };
    struct AvibeFindAll findAll = { 0 };
    struct AvibeSymList symList = { 0 };
    struct AvibeProject project = { 0 };
    Object *findAllWnd = NULL;
    struct AvibePrefsWindow prefsWin = { 0 };
    struct AvibeWizard wizard;
    struct AvibeTreeOps treeOps;
    struct AvibeGotoWin gotoWin;
    Object *gotoWnd = NULL;
    static struct AvibeLookup lookup;   /* gross (2 Indizes, 64 KB): nicht auf den Stack */
    Object *lookupInfoWnd = NULL;
    Object *lookupCompleteWnd = NULL;
    struct AvibeProjSet projSet;
    Object *projSetWnd = NULL;
    char searchText[128] = "";
    ULONG bracketX = (ULONG)-1, bracketY = (ULONG)-1;
    Object *bracketEditor = NULL;
    struct AvibeBuild build = { 0 };
    Object *wizardWnd = NULL;
    Object *treeOpsWnd = NULL;
    Object *prefsWnd = NULL;
    struct AvibeAutosave autosave = { 0 };
    ULONG sigs = 0;
    LONG pendingReturnID = 0;
    BOOL hasPendingReturnID = FALSE;
    BOOL running = TRUE;
    int result = 20;

#ifdef AVIBE_DEV
    (void)AvibeLogOpen();
#endif
    AVIBE_LOG("Avibe Coder " AVIBE_VERSION_STRING " gestartet\n");

    /* Katalog fuer die Sprache des Benutzers; ohne locale.library bleibt es Englisch. */
    (void)AvibeLocaleInit();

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

    /* Alle benoetigten Klassen vorhanden? Sonst Hinweisfenster und Ende. */
    if (!AvibeCheckClasses())
        goto cleanup;

    if (!AvibeEditorInit())
    {
        struct EasyStruct errorRequest =
        {
            sizeof(struct EasyStruct),
            0,
            (STRPTR)MSG(MSG_AVIBE_CODER),
            (STRPTR)MSG(MSG_AVIBEEDITOR_MCC_COULD_NOT_BE),
            (STRPTR)MSG(MSG_OK),
            NULL,
            NULL
        };

        AVIBE_LOG("FEHLER: AvibeEditor.mcc konnte nicht geladen werden\n");
        EasyRequestArgs(NULL, &errorRequest, NULL, NULL);
        goto cleanup;
    }
    AVIBE_LOG("AvibeEditor.mcc bereit\n");

    /* Einstellungen laden, bevor der erste Editor entsteht. */
    AvibePrefsInit(&prefsWin);
    AvibeWizardInit(&wizard);
    AvibeTreeOpsInit(&treeOps);
    AvibeGotoWinInit(&gotoWin);
    AvibeProjSetInit(&projSet);
    AvibeLookupInit(&lookup);
    AvibeNavReset();
    AvibeRecentLoad();

    /* avibe.library fuer die Syntaxfaerbung; ohne sie bleibt der Text ungefaerbt. */
    AvibeSyntaxInit();

    /* Takt fuer das automatische Sichern; ohne timer.device laeuft das
       Programm ohne diese Funktion weiter. */
    if (AvibeAutosaveInit(&autosave))
        AvibeAutosaveSetInterval(&autosave,
                                 AvibePrefsGeneral()->autosaveMinutes);
    else
        AVIBE_LOG("HINWEIS: automatisches Sichern nicht verfuegbar\n");

    /* Menueleiste als eigenstaendige Komponente erstellen. */
    menustrip = AvibeCreateMenuStrip();
    if (menustrip == NULL)
    {
        AVIBE_LOG("FEHLER: Menueleiste konnte nicht erstellt werden\\n");
        goto cleanup;
    }

    /* Editor-Grundlayout erstellen. */
    if (!AvibeShellInit(&shell))
    {
        AVIBE_LOG("FEHLER: Shell konnte nicht vorbereitet werden\n");
        goto cleanup;
    }

    if (!AvibeFindAllInit(&findAll))
    {
        AVIBE_LOG("FEHLER: Suchen in Dateien konnte nicht vorbereitet werden\n");
        goto cleanup;
    }

    if (!AvibeSymListInit(&symList) || !AvibeSymListCreateViews(&symList))
    {
        AVIBE_LOG("FEHLER: Listen Fkt/Str/Sym konnten nicht erstellt werden\n");
        goto cleanup;
    }

    AvibeProjectInit(&project);
    if (!AvibeBuildInit(&build))
    {
        AVIBE_LOG("FEHLER: Build konnte nicht initialisiert werden\n");
        goto cleanup;
    }
    toolbar = AvibeToolbarCreate(&toolbarBar);
    if (toolbar == NULL)
    {
        AVIBE_LOG("FEHLER: Werkzeugleiste konnte nicht erstellt werden\n");
        goto cleanup;
    }
    layout = AvibeCreateEditorLayout(&tabsGroup, &pageGroup, &statusText,
                                     &shell, &findAll, &symList, &project,
                                     &build, toolbar);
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

    /* MUI-Oberflaeche erstellen. */
    app = ApplicationObject,
        MUIA_Application_Title, MSG(MSG_AVIBE_CODER),
        MUIA_Application_Version, AVIBE_VER_STRING,
        MUIA_Application_Author, AVIBE_AUTHOR,
        MUIA_Application_Copyright, AVIBE_COPYRIGHT,
        MUIA_Application_Description, AVIBE_DESCRIPTION,
        MUIA_Application_UsedClasses, usedClasses,
        MUIA_Application_Menustrip, menustrip,
        SubWindow, wnd,
    End;

    if (app == NULL || wnd == NULL)
    {
        AVIBE_LOG("FEHLER: MUI-Objekte konnten nicht erstellt werden\n");
        goto cleanup;
    }

    /* Die Dokumente werden erst nach dem Oeffnen des Fensters angelegt. */
    AvibeWorkspaceInit(&workspace, app, wnd, tabsGroup, pageGroup);
    AvibeShellAttach(&shell, app);
    AvibeBuildAttach(&build, app);
    build.pages = findAll.bottomPages;

    /* "Suchen in Dateien" ist ein eigenes Fenster der Anwendung. */
    findAllWnd = AvibeFindAllCreateWindow(&findAll);
    if (findAllWnd == NULL)
    {
        AVIBE_LOG("FEHLER: Fenster Suchen in Dateien nicht erstellt\n");
        goto cleanup;
    }
    IDoMethod(app, OM_ADDMEMBER, findAllWnd);
    AvibeFindAllAttach(&findAll, app);
    AvibeSymListAttach(&symList, app);
    AvibeProjectAttach(&project, app);
    AvibeProjectCreateContextMenu(&project);

    /* Einstellungsfenster */
    prefsWnd = AvibePrefsCreateWindow(&prefsWin);
    if (prefsWnd == NULL)
    {
        AVIBE_LOG("FEHLER: Einstellungsfenster nicht erstellt\n");
        goto cleanup;
    }
    IDoMethod(app, OM_ADDMEMBER, prefsWnd);
    AvibePrefsAttach(&prefsWin, app);

    /* Projektassistent */
    wizardWnd = AvibeWizardCreateWindow(&wizard);
    if (wizardWnd == NULL)
    {
        AVIBE_LOG("FEHLER: Projektassistent nicht erstellt\n");
        goto cleanup;
    }
    IDoMethod(app, OM_ADDMEMBER, wizardWnd);
    AvibeWizardAttach(&wizard, app);

    treeOpsWnd = AvibeTreeOpsCreateWindow(&treeOps);
    if (treeOpsWnd == NULL)
    {
        AVIBE_LOG("FEHLER: Namensfenster fuer den Projektbaum fehlt\n");
        goto cleanup;
    }
    IDoMethod(app, OM_ADDMEMBER, treeOpsWnd);
    AvibeTreeOpsAttach(&treeOps, app);

    gotoWnd = AvibeGotoWinCreate(&gotoWin);
    if (gotoWnd == NULL)
    {
        AVIBE_LOG("FEHLER: Fenster Gehe zu Zeile fehlt\n");
        goto cleanup;
    }
    IDoMethod(app, OM_ADDMEMBER, gotoWnd);
    AvibeGotoWinAttach(&gotoWin, app);

    projSetWnd = AvibeProjSetCreate(&projSet);
    if (projSetWnd == NULL)
    {
        AVIBE_LOG("FEHLER: Fenster Projekteinstellungen fehlt\n");
        goto cleanup;
    }
    IDoMethod(app, OM_ADDMEMBER, projSetWnd);
    AvibeProjSetAttach(&projSet, app);

    lookupInfoWnd = AvibeLookupCreateInfoWindow(&lookup);
    lookupCompleteWnd = AvibeLookupCreateCompleteWindow(&lookup);
    if (lookupInfoWnd == NULL || lookupCompleteWnd == NULL)
    {
        AVIBE_LOG("FEHLER: Nachschlage-Fenster fehlen\n");
        goto cleanup;
    }
    IDoMethod(app, OM_ADDMEMBER, lookupInfoWnd);
    IDoMethod(app, OM_ADDMEMBER, lookupCompleteWnd);
    AvibeLookupAttach(&lookup, app);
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
        Object *findAllItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_FINDALL);
        lineNumbersMenuItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_TOGGLE_LINE_NUMBERS);
        whitespaceMenuItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_TOGGLE_WHITESPACE);
        {
            ULONG k;

            for (k = 0; k < AVIBE_MENU_LANG_COUNT; k++)
                languageItems[k] = (Object *)IDoMethod(
                    menustrip, MUIM_FindUData, AVIBE_MENU_LANG_FIRST + k);
        }
        Object *foldAllItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_FOLD_ALL);
        Object *unfoldAllItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_UNFOLD_ALL);
        Object *closeItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_CLOSE_DOCUMENT);
        Object *saveAllItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_SAVE_ALL);
        Object *nextDocItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_NEXT_DOCUMENT);
        Object *previousDocItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_PREVIOUS_DOCUMENT);
        Object *aboutItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_ABOUT);
        Object *prefsItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_PREFS);
        Object *projectOpenItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_PROJECT_OPEN);
        Object *projectCloseItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_PROJECT_CLOSE);
        Object *projectRefreshItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_PROJECT_REFRESH);
        Object *projectWizardItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_PROJECT_WIZARD);
        Object *buildItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_BUILD);
        Object *buildCleanItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_BUILD_CLEAN);
        Object *buildStopItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_BUILD_STOP);
        Object *runItem = (Object *)IDoMethod(
            menustrip, MUIM_FindUData, AVIBE_MENU_RUN);

        if (newItem == NULL || openItem == NULL ||
            saveItem == NULL || saveAsItem == NULL ||
            quitItem == NULL || undoItem == NULL ||
            redoItem == NULL || cutItem == NULL || copyItem == NULL ||
            pasteItem == NULL || selectAllItem == NULL ||
            findAllItem == NULL ||
            lineNumbersMenuItem == NULL ||
            whitespaceMenuItem == NULL ||
            foldAllItem == NULL || unfoldAllItem == NULL ||
            closeItem == NULL || saveAllItem == NULL ||
            nextDocItem == NULL || previousDocItem == NULL ||
            aboutItem == NULL || prefsItem == NULL ||
            projectOpenItem == NULL || projectCloseItem == NULL ||
            projectRefreshItem == NULL || projectWizardItem == NULL ||
            buildItem == NULL || buildCleanItem == NULL ||
            buildStopItem == NULL ||
            languageItems[0] == NULL || languageItems[AVIBE_MENU_LANG_COUNT - 1] == NULL)
        {
            AVIBE_LOG("FEHLER: Menueeintraege nicht verfuegbar\n");
            goto cleanup;
        }

        /* Anzeige beim Start nach den Einstellungen (vor den Benachrichtigungen,
           damit das Setzen keinen Auftrag ausloest). */
        set(lineNumbersMenuItem, MUIA_Menuitem_Checked,
            AvibePrefsGeneral()->startLineNumbers != 0 ? TRUE : FALSE);
        set(whitespaceMenuItem, MUIA_Menuitem_Checked,
            AvibePrefsGeneral()->startWhitespace != 0 ? TRUE : FALSE);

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
        /* Die Bearbeiten-Befehle gehen an den Editor des aktiven Dokuments;
           sie laufen deshalb ueber die Hauptschleife. */
        IDoMethod(undoItem, MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
                  app, 2, MUIM_Application_ReturnID, AVIBE_MENU_UNDO);
        IDoMethod(redoItem, MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
                  app, 2, MUIM_Application_ReturnID, AVIBE_MENU_REDO);
        IDoMethod(cutItem, MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
                  app, 2, MUIM_Application_ReturnID, AVIBE_MENU_CUT);
        IDoMethod(copyItem, MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
                  app, 2, MUIM_Application_ReturnID, AVIBE_MENU_COPY);
        IDoMethod(pasteItem, MUIM_Notify, MUIA_Menuitem_Trigger, MUIV_EveryTime,
                  app, 2, MUIM_Application_ReturnID, AVIBE_MENU_PASTE);
        IDoMethod(selectAllItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_SELECT_ALL);
        IDoMethod(closeItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_CLOSE_DOCUMENT);
        IDoMethod(saveAllItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_SAVE_ALL);
        IDoMethod(nextDocItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_NEXT_DOCUMENT);
        IDoMethod(previousDocItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_PREVIOUS_DOCUMENT);
        IDoMethod(findAllItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_FINDALL);
        IDoMethod(prefsItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_PREFS);
        IDoMethod(projectOpenItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_PROJECT_OPEN);
        IDoMethod(projectCloseItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_PROJECT_CLOSE);
        IDoMethod(projectRefreshItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_PROJECT_REFRESH);
        IDoMethod(buildItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_BUILD);
        IDoMethod(buildCleanItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_BUILD_CLEAN);
        {
            static const LONG newItems[] = {
                AVIBE_MENU_FINDPROJECT, AVIBE_MENU_TREE_NEWFILE,
                AVIBE_MENU_TREE_NEWDIR, AVIBE_MENU_TREE_RENAME,
                AVIBE_MENU_TREE_DELETE, AVIBE_MENU_PROJECT_IMPORT,
                AVIBE_MENU_SHORTCUTS, AVIBE_MENU_HELP_GUIDE
            };
            ULONG k;

            for (k = 0; k < sizeof(newItems) / sizeof(newItems[0]); k++)
            {
                Object *extra = (Object *)IDoMethod(
                    menustrip, MUIM_FindUData, newItems[k]);

                if (extra != NULL)
                    IDoMethod(extra, MUIM_Notify, MUIA_Menuitem_Trigger,
                              MUIV_EveryTime, app, 2,
                              MUIM_Application_ReturnID, newItems[k]);
            }

            /* Editor-Komfort, Projekteinstellungen, Zuletzt geoeffnet: IDs 60..99. */
            for (k = AVIBE_MENU_GOTO_LINE; k < AVIBE_MENU_RECENT_PROJECT + AVIBE_RECENT_MAX; k++)
            {
                Object *extra = (Object *)IDoMethod(
                    menustrip, MUIM_FindUData, k);

                if (extra != NULL)
                    IDoMethod(extra, MUIM_Notify, MUIA_Menuitem_Trigger,
                              MUIV_EveryTime, app, 2,
                              MUIM_Application_ReturnID, k);
            }
        }
        if (runItem != NULL)
            IDoMethod(runItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                      MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                      AVIBE_MENU_RUN);
        IDoMethod(buildStopItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_BUILD_STOP);
        IDoMethod(projectWizardItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_PROJECT_WIZARD);
        IDoMethod(aboutItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_ABOUT);
        IDoMethod(lineNumbersMenuItem, MUIM_Notify,
                  MUIA_Menuitem_Checked, MUIV_EveryTime,
                  app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_TOGGLE_LINE_NUMBERS);
        IDoMethod(foldAllItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_FOLD_ALL);
        IDoMethod(unfoldAllItem, MUIM_Notify, MUIA_Menuitem_Trigger,
                  MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_UNFOLD_ALL);
        IDoMethod(whitespaceMenuItem, MUIM_Notify,
                  MUIA_Menuitem_Checked, MUIV_EveryTime,
                  app, 2, MUIM_Application_ReturnID,
                  AVIBE_MENU_TOGGLE_WHITESPACE);
        {
            ULONG k;

            /* Sprachwahl: Trigger (nicht Checked), damit das Nachfuehren der
               Haken beim Dokumentwechsel keinen Auftrag ausloest. */
            for (k = 0; k < AVIBE_MENU_LANG_COUNT; k++)
            {
                if (languageItems[k] != NULL)
                    IDoMethod(languageItems[k], MUIM_Notify,
                              MUIA_Menuitem_Trigger, MUIV_EveryTime,
                              app, 2, MUIM_Application_ReturnID,
                              AVIBE_MENU_LANG_FIRST + k);
            }
        }
    }

    /* Werkzeugleiste: Klicks melden dieselben Auftraege wie das Menue. */
    AvibeToolbarConnect(toolbarBar, app);
    AvibeDropAttach(wnd);

    /* Fenster schliessen beendet die Anwendung. */
    IDoMethod(wnd, MUIM_Notify,
        MUIA_Window_CloseRequest, TRUE,
        (APTR)app, 2,
        MUIM_Application_ReturnID,
        MUIV_Application_ReturnID_Quit);

    {
        const struct AvibeGeneralPrefs *general = AvibePrefsGeneral();

        /* Gemerkte Fensterposition und Standardseite unten. */
        if (general->rememberWindow && general->winWidth > 0 &&
            general->winHeight > 0)
            SetAttrs(wnd,
                     MUIA_Window_LeftEdge, general->winLeft,
                     MUIA_Window_TopEdge, general->winTop,
                     MUIA_Window_Width, general->winWidth,
                     MUIA_Window_Height, general->winHeight,
                     TAG_DONE);
        if (findAll.bottomPages != NULL)
            set(findAll.bottomPages, MUIA_Group_ActivePage,
                general->bottomPage);
    }

    SetAttrs(wnd, MUIA_Window_Open, TRUE, TAG_DONE);

    /* Ohne gemerkte Groesse fuellt das Fenster den ganzen Bildschirm; eine
       gemerkte Groesse wird nur zurechtgerueckt (anderer Bildschirm). */
    AvibeFitWindowToScreen(wnd, !(AvibePrefsGeneral()->rememberWindow &&
                                  AvibePrefsGeneral()->winWidth > 0 &&
                                  AvibePrefsGeneral()->winHeight > 0));

    /*
     * Dokumente anlegen, wenn das Fenster offen ist: Reiter und Editoren
     * werden zur Laufzeit in die offene Oberflaeche eingefuegt. Zuletzt
     * offene Dateien wiederherstellen, sonst ein leeres Dokument anlegen.
     */
    /* Zuerst Sicherungen eines abgestuerzten Laufs anbieten: sie haben
       Vorrang vor den Dateien der gemerkten Sitzung. */
    (void)AvibeAutosaveRecover(&workspace);
    if (AvibePrefsGeneral()->restoreSession)
        AvibeWorkspaceRestoreSession(&workspace);
    if (AvibeWorkspaceActiveDocument(&workspace) == NULL &&
        !AvibeWorkspaceNew(&workspace))
    {
        AVIBE_LOG("FEHLER: Dokument konnte nicht angelegt werden\n");
        goto cleanup;
    }
    editor = AvibeWorkspaceActiveEditor(&workspace);
    AvibeWorkspaceRefresh(&workspace);

    /* Zuletzt benutzten Projektordner wieder oeffnen. */
    if (AvibePrefsProjectDir()[0] != '\0')
    {
        if (AvibeProjectOpen(&project, AvibePrefsProjectDir()))
            AvibePrefsSetProjectInfo(&project.info);
        else
            AVIBE_LOG("PROJEKT: letzter Projektordner nicht lesbar\n");
    }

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
                (void)AvibeWorkspaceNew(&workspace);
                /* Menue-Ausloeser kommen doppelt an: das zweite Neu verwerfen. */
                AvibeDrainAfterDialog(app, AVIBE_MENU_NEW, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;

            case AVIBE_MENU_OPEN:
                AvibeWorkspaceOpen(&workspace);
                AvibeDrainAfterDialog(app, AVIBE_MENU_OPEN, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;

            case AVIBE_MENU_SAVE:
                (void)AvibeWorkspaceSave(&workspace, FALSE);
                AvibeDrainAfterDialog(app, AVIBE_MENU_SAVE, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;

            case AVIBE_MENU_SAVE_AS:
                (void)AvibeWorkspaceSave(&workspace, TRUE);
                AvibeDrainAfterDialog(app, AVIBE_MENU_SAVE_AS, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;

            case AVIBE_MENU_SAVE_ALL:
                AvibeWorkspaceSaveAll(&workspace);
                AvibeDrainAfterDialog(app, AVIBE_MENU_SAVE_ALL, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;

            case AVIBE_MENU_CLOSE_DOCUMENT:
                AvibeWorkspaceCloseActive(&workspace);
                AvibeDrainAfterDialog(app, AVIBE_MENU_CLOSE_DOCUMENT, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;

            case AVIBE_MENU_NEXT_DOCUMENT:
                AvibeWorkspaceCycle(&workspace, 1);
                AvibeDrainAfterDialog(app, AVIBE_MENU_NEXT_DOCUMENT, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;

            case AVIBE_MENU_PREVIOUS_DOCUMENT:
                AvibeWorkspaceCycle(&workspace, -1);
                AvibeDrainAfterDialog(app, AVIBE_MENU_PREVIOUS_DOCUMENT, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;

            case AVIBE_MENU_UNDO:
                if (editor != NULL)
                    DoMethod(editor, MUIM_AvibeEditor_ARexxCmd, MSG(MSG_UNDO_2));
                AvibeDrainAfterDialog(app, AVIBE_MENU_UNDO, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;

            case AVIBE_MENU_REDO:
                if (editor != NULL)
                    DoMethod(editor, MUIM_AvibeEditor_ARexxCmd, MSG(MSG_REDO_2));
                AvibeDrainAfterDialog(app, AVIBE_MENU_REDO, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;

            case AVIBE_MENU_CUT:
                if (editor != NULL)
                    DoMethod(editor, MUIM_AvibeEditor_ARexxCmd, MSG(MSG_CUT_2));
                AvibeDrainAfterDialog(app, AVIBE_MENU_CUT, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;

            case AVIBE_MENU_COPY:
                if (editor != NULL)
                    DoMethod(editor, MUIM_AvibeEditor_ARexxCmd, MSG(MSG_COPY_2));
                AvibeDrainAfterDialog(app, AVIBE_MENU_COPY, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;

            case AVIBE_MENU_PASTE:
                if (editor != NULL)
                    DoMethod(editor, MUIM_AvibeEditor_ARexxCmd, MSG(MSG_PASTE_2));
                AvibeDrainAfterDialog(app, AVIBE_MENU_PASTE, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;

            case AVIBE_MENU_SELECT_ALL:
                if (editor != NULL)
                    DoMethod(editor, MUIM_AvibeEditor_MarkText, 0, 0, 0,
                             MUIV_AvibeEditor_MarkText_All);
                AvibeDrainAfterDialog(app, AVIBE_MENU_SELECT_ALL, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;

            case AVIBE_MENU_ABOUT:
                if (aboutWnd != NULL)
                {
                    set(aboutWnd, MUIA_Window_Open, TRUE);
                    IDoMethod(aboutWnd, MUIM_Window_ToFront);
                }
                else
                    AvibeUiShowMessage(app, wnd, MSG(MSG_ABOUT_AVIBE_CODER_2),
                                     MSG(MSG_THE_CLASS_ABOUTBOX_MCC_IS));
                break;

            case AVIBE_MENU_FINDALL:
                AvibeFindAllSetProjectDir(&findAll, project.dir);
                AvibeFindAllShow(&findAll, &workspace);
                break;

            case AVIBE_MENU_GOTO_LINE:
            case AVIBE_KEYREQ_GOTO_LINE:
                AvibeGotoWinShow(&gotoWin, &workspace);
                break;

            case AVIBE_MENU_FIND_WORD:
                if (editor != NULL &&
                    AvibeEditWordAtCursor(editor, searchText, sizeof(searchText)))
                {
                    /* naechstes Vorkommen des Wortes (gross/klein beachtet) */
                    if (!AvibeEditFind(editor, searchText, FALSE, TRUE))
                        AvibeUiShowMessage(app, wnd, MSG(MSG_EDIT),
                                           MSG(MSG_NOT_FOUND_TEXT));
                }
                break;

            case AVIBE_MENU_FIND_NEXT:
            case AVIBE_MENU_FIND_PREV:
            case AVIBE_KEYREQ_FIND_NEXT:
            case AVIBE_KEYREQ_FIND_PREV:
                if (editor != NULL)
                {
                    BOOL backwards = (returnID == AVIBE_MENU_FIND_PREV ||
                                      returnID == AVIBE_KEYREQ_FIND_PREV);
                    BOOL cs = FALSE;

                    if (searchText[0] == '\0')
                    {
                        /* zuerst der Text aus dem Suchfenster, sonst das Wort am Cursor */
                        STRPTR typed = NULL;

                        get(findAll.findString, MUIA_String_Contents, &typed);
                        if (typed != NULL && typed[0] != '\0')
                            snprintf(searchText, sizeof(searchText), "%s", typed);
                        else
                            (void)AvibeEditWordAtCursor(editor, searchText,
                                                        sizeof(searchText));
                    }
                    if (searchText[0] == '\0')
                        AvibeUiShowMessage(app, wnd, MSG(MSG_EDIT),
                                           MSG(MSG_NO_SEARCH_TEXT));
                    else
                    {
                        ULONG caseValue = FALSE;

                        get(findAll.caseCheck, MUIA_Selected, &caseValue);
                        cs = caseValue != FALSE;
                        if (!AvibeEditFind(editor, searchText, backwards, cs))
                            AvibeUiShowMessage(app, wnd, MSG(MSG_EDIT),
                                               MSG(MSG_NOT_FOUND_TEXT));
                    }
                }
                break;

            case AVIBE_MENU_INDENT:
            case AVIBE_KEYREQ_INDENT:
                (void)AvibeEditIndent(editor, FALSE);
                break;

            case AVIBE_MENU_UNINDENT:
            case AVIBE_KEYREQ_UNINDENT:
                (void)AvibeEditIndent(editor, TRUE);
                break;

            case AVIBE_MENU_TOGGLE_COMMENT:
            {
                struct AvibeDocument *cdoc = AvibeWorkspaceActiveDocument(&workspace);

                AvibeLogEvent("COMMENT: Menue, Dokument", cdoc != NULL ? 1 : 0);
                if (editor != NULL && cdoc != NULL)
                {
                    BOOL done;

                    AvibeLogEvent("COMMENT: Sprache", cdoc->language);
                    done = AvibeEditToggleComment(editor, cdoc->language);
                    AvibeLogEvent("COMMENT: Ergebnis", done ? 1 : 0);
                    if (!done)
                        AvibeUiShowMessage(app, wnd, MSG(MSG_EDIT),
                                           MSG(MSG_NO_LINE_COMMENT));
                }
                break;
            }

            case AVIBE_MENU_MATCH_BRACKET:
                (void)AvibeEditJumpToBracket(editor);
                break;

            case AVIBE_MENU_BOOKMARK_SET:
            case AVIBE_MENU_BOOKMARK_SET + 1:
            case AVIBE_MENU_BOOKMARK_SET + 2:
                AvibeEditSetBookmark(editor, (ULONG)(returnID - AVIBE_MENU_BOOKMARK_SET + 1));
                break;

            case AVIBE_MENU_BOOKMARK_GOTO:
            case AVIBE_MENU_BOOKMARK_GOTO + 1:
            case AVIBE_MENU_BOOKMARK_GOTO + 2:
                AvibeNavRemember(&workspace);
                AvibeEditGotoBookmark(editor, (ULONG)(returnID - AVIBE_MENU_BOOKMARK_GOTO + 1));
                break;

            case AVIBE_MENU_PREFS:
                AvibePrefsShow(&prefsWin);
                break;

            case AVIBE_MENU_SHORTCUTS:
                AvibeHelpShowShortcuts(&lookup);
                break;

            case AVIBE_MENU_HELP_GUIDE:
                AvibeHelpOpenGuide(app, wnd);
                break;

            case AVIBE_MENU_LOOKUP_DEF:
                AvibeLookupDefinition(&lookup, &workspace, &project);
                break;

            case AVIBE_MENU_LOOKUP_DOC:
                AvibeLookupAutodoc(&lookup, &workspace);
                break;

            case AVIBE_MENU_NAV_BACK:
                (void)AvibeNavBack(&workspace);
                break;

            case AVIBE_MENU_NAV_FORWARD:
                (void)AvibeNavForward(&workspace);
                break;

            case AVIBE_MENU_COMPLETE:
            case AVIBE_KEYREQ_COMPLETE:
                AvibeLookupComplete(&lookup, &workspace, &project);
                break;

            case AVIBE_MENU_PROJECT_SETTINGS:
                AvibeProjSetShow(&projSet, &project);
                break;

            case AVIBE_ID_DROP:
            {
                char dropped[AVIBE_DROP_PATHLEN];
                BOOL droppedDir = FALSE;

                while (AvibeDropNext(dropped, sizeof(dropped), &droppedDir))
                {
                    if (droppedDir)
                    {
                        if (AvibeProjectOpen(&project, dropped))
                        {
                            AvibePrefsSetProjectDir(project.dir);
                            AvibePrefsSetProjectInfo(&project.info);
                            AvibePrefsRefreshDevelopment(&prefsWin);
                        }
                        else
                            AvibeUiShowMessage(app, wnd, MSG(MSG_OPEN_PROJECT_2),
                                               MSG(MSG_THE_FOLDER_CANNOT_BE_READ));
                    }
                    else
                        (void)AvibeWorkspaceOpenPath(&workspace, dropped, FALSE);
                }
                break;
            }

            case AVIBE_MENU_RECENT_FILE ... AVIBE_MENU_RECENT_FILE + AVIBE_RECENT_MAX - 1:
            {
                CONST_STRPTR recent = AvibeRecentFile((ULONG)(returnID - AVIBE_MENU_RECENT_FILE));

                if (recent != NULL)
                {
                    char copy[AVIBE_RECENT_PATHLEN];

                    snprintf(copy, sizeof(copy), "%s", recent);   /* die Liste aendert sich beim Oeffnen */
                    (void)AvibeWorkspaceOpenPath(&workspace, copy, FALSE);
                }
                break;
            }

            case AVIBE_MENU_RECENT_PROJECT ... AVIBE_MENU_RECENT_PROJECT + AVIBE_RECENT_MAX - 1:
            {
                CONST_STRPTR recent = AvibeRecentProject((ULONG)(returnID - AVIBE_MENU_RECENT_PROJECT));

                if (recent != NULL)
                {
                    char copy[AVIBE_RECENT_PATHLEN];

                    snprintf(copy, sizeof(copy), "%s", recent);
                    if (AvibeProjectOpen(&project, copy))
                    {
                        AvibePrefsSetProjectDir(project.dir);
                        AvibePrefsSetProjectInfo(&project.info);
                        AvibePrefsRefreshDevelopment(&prefsWin);
                    }
                    else
                        AvibeUiShowMessage(app, wnd, MSG(MSG_OPEN_PROJECT_2),
                                           MSG(MSG_THE_FOLDER_CANNOT_BE_READ));
                }
                break;
            }

            case AVIBE_MENU_PROJECT_OPEN:
            {
                char chosen[AVIBE_PROJECT_PATHLEN];

                if (AvibeProjectChooseFolder(app, wnd,
                                             project.dir[0] != '\0'
                                                 ? project.dir
                                                 : AvibePrefsProjectDir(),
                                             chosen, sizeof(chosen)))
                {
                    if (AvibeProjectOpen(&project, chosen))
                    {
                        AvibePrefsSetProjectDir(project.dir);
                        AvibePrefsSetProjectInfo(&project.info);
                        AvibePrefsRefreshDevelopment(&prefsWin);
                    }
                    else
                        AvibeUiShowMessage(app, wnd, MSG(MSG_OPEN_PROJECT_2),
                                           MSG(MSG_THE_FOLDER_CANNOT_BE_READ));
                }
                AvibeDrainAfterDialog(app, AVIBE_MENU_PROJECT_OPEN, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;
            }

            case AVIBE_MENU_PROJECT_CLOSE:
                AvibeProjectClose(&project);
                AvibePrefsSetProjectDir("");
                AvibePrefsSetProjectInfo(NULL);
                AvibePrefsRefreshDevelopment(&prefsWin);
                break;

            case AVIBE_MENU_PROJECT_WIZARD:
            {
                char parent[AVIBE_PROJECT_PATHLEN];
                ULONG length;

                /* Vorschlag: Ordner ueber dem aktuellen Projekt. */
                parent[0] = '\0';
                if (project.dir[0] != '\0')
                {
                    snprintf(parent, sizeof(parent), "%s", project.dir);
                    length = (ULONG)strlen(parent);
                    while (length > 0 && parent[length - 1] != '/' &&
                           parent[length - 1] != ':')
                        length--;
                    if (length > 1 && parent[length - 1] == '/')
                        length--;
                    parent[length] = '\0';
                }
                AvibeWizardShow(&wizard, parent);
                break;
            }

            case AVIBE_ID_WIZARD_CREATE:
            case AVIBE_ID_WIZARD_CANCEL:
            {
                char created[AVIBE_PROJECT_PATHLEN];

                AvibeWizardHandle(&wizard, returnID, created, sizeof(created));
                if (created[0] != '\0')
                {
                    if (AvibeProjectOpen(&project, created))
                    {
                        AvibePrefsSetProjectDir(project.dir);
                        AvibePrefsSetProjectInfo(&project.info);
                        AvibePrefsRefreshDevelopment(&prefsWin);
                    }
                    else
                        AvibeUiShowMessage(app, wnd, MSG(MSG_NEW_PROJECT_2),
                                           MSG(MSG_THE_NEW_PROJECT_CANNOT_BE));
                }
                break;
            }

            case AVIBE_MENU_FINDPROJECT:
                AvibeFindAllSetProjectDir(&findAll, project.dir);
                AvibeFindAllShowProject(&findAll, &workspace);
                break;

            case AVIBE_MENU_PROJECT_IMPORT:
            {
                char chosen[AVIBE_PROJECT_PATHLEN];

                if (AvibeProjectChooseFolder(app, wnd,
                                             project.dir[0] != '\0'
                                                 ? project.dir
                                                 : AvibePrefsProjectDir(),
                                             chosen, sizeof(chosen)) &&
                    AvibeImportFolder(app, wnd, chosen))
                {
                    if (AvibeProjectOpen(&project, chosen))
                    {
                        AvibePrefsSetProjectDir(project.dir);
                        AvibePrefsSetProjectInfo(&project.info);
                        AvibePrefsRefreshDevelopment(&prefsWin);
                    }
                    else
                        AvibeUiShowMessage(app, wnd, MSG(MSG_IMPORT_FOLDER),
                                           MSG(MSG_THE_IMPORTED_PROJECT_CANNOT_BE));
                }
                AvibeDrainAfterDialog(app, AVIBE_MENU_PROJECT_IMPORT, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;
            }

            case AVIBE_MENU_TREE_NEWFILE:
                AvibeTreeOpsBegin(&treeOps, &project, AVIBE_TREEOPS_NEWFILE);
                break;

            case AVIBE_MENU_TREE_NEWDIR:
                AvibeTreeOpsBegin(&treeOps, &project, AVIBE_TREEOPS_NEWDIR);
                break;

            case AVIBE_MENU_TREE_RENAME:
                AvibeTreeOpsBegin(&treeOps, &project, AVIBE_TREEOPS_RENAME);
                break;

            case AVIBE_MENU_TREE_DELETE:
                AvibeTreeOpsDelete(&treeOps, &project, &workspace);
                break;

            case AVIBE_MENU_PROJECT_REFRESH:
                /* Vom Assistenten angelegte Projekte: Makefile aus den Quelldateien in src/. */
                if (project.dir[0] != '\0' && project.info.type[0] != '\0')
                    AvibeProjectWriteMakefile(project.dir, &project.info);
                if (project.dir[0] != '\0' && !AvibeProjectRefresh(&project))
                    AvibeUiShowMessage(app, wnd, MSG(MSG_PROJECT_TREE),
                                       MSG(MSG_THE_PROJECT_FOLDER_CAN_NO));
                break;

            case AVIBE_MENU_TOGGLE_LINE_NUMBERS:
            {
                ULONG checked = FALSE;

                /* Der Zeilennummernrand ist Teil von AvibeEditor.mcc. */
                get(lineNumbersMenuItem, MUIA_Menuitem_Checked, &checked);
                AvibeWorkspaceSetLineNumbers(&workspace, checked != FALSE);
                break;
            }

            case AVIBE_MENU_FOLD_ALL:
                AvibeEditorFoldAll(editor);
                break;

            case AVIBE_MENU_UNFOLD_ALL:
                AvibeEditorUnfoldAll(editor);
                break;

            case AVIBE_MENU_LANG_FIRST ... AVIBE_MENU_LANG_FIRST + AVIBE_MENU_LANG_COUNT - 1:
            {
                struct AvibeDocument *doc = AvibeWorkspaceActiveDocument(&workspace);

                if (doc != NULL)
                {
                    doc->languageChoice = (ULONG)(returnID - AVIBE_MENU_LANG_FIRST);
                    AvibeSyntaxSetupDocument(doc);
                }
                shownLanguage = 0xFFFFFFFFUL;   /* Haken neu setzen */
                break;
            }

            case AVIBE_MENU_TOGGLE_WHITESPACE:
            {
                ULONG checked = FALSE;

                get(whitespaceMenuItem, MUIA_Menuitem_Checked, &checked);
                AvibeWorkspaceSetWhitespace(&workspace, checked != FALSE);
                break;
            }

            case AVIBE_MENU_BUILD:
            case AVIBE_ID_BUILD_RUN:
                AvibeStartBuild(&build, &project, &workspace, app, wnd,
                                findAll.bottomPages, FALSE);
                break;

            case AVIBE_MENU_RUN:
            case AVIBE_ID_BUILD_START:
                AvibeStartProgram(&build, &project, app, wnd,
                                  findAll.bottomPages, FALSE);
                break;

            case AVIBE_MENU_DEBUG_GDB:
                AvibeStartProgram(&build, &project, app, wnd,
                                  findAll.bottomPages, TRUE);
                break;

            case AVIBE_MENU_LOAD_CRASHLOG:
            {
                STRPTR logPath = NULL;

                if (AvibeRequestFile(app, wnd, FALSE, "", &logPath) && logPath != NULL)
                {
                    STRPTR logText = NULL;
                    ULONG logLength = 0;
                    LONG logError = 0;

                    if (AvibeFileRead(logPath, &logText, &logLength, &logError))
                    {
                        if (findAll.bottomPages != NULL)
                            set(findAll.bottomPages, MUIA_Group_ActivePage, 4);
                        AvibeBuildShowText(&build, project.dir, MSG(MSG_CRASH_LOG_TITLE), logText);
                        AvibeFileFree(logText);
                    }
                    else
                        AvibeUiShowMessage(app, wnd, MSG(MSG_CRASH_LOG_TITLE),
                                           MSG(MSG_CRASH_LOG_UNREADABLE));
                    FreeVec(logPath);
                }
                AvibeDrainAfterDialog(app, AVIBE_MENU_LOAD_CRASHLOG, &sigs,
                                      &pendingReturnID, &hasPendingReturnID);
                break;
            }

            case AVIBE_MENU_BUILD_CLEAN:
            case AVIBE_ID_BUILD_CLEAN:
                AvibeStartBuild(&build, &project, &workspace, app, wnd,
                                findAll.bottomPages, TRUE);
                break;

            case AVIBE_MENU_BUILD_STOP:
                AvibeBuildAbort(&build);
                break;

            case AVIBE_ID_BUILD_STOP:
            case AVIBE_ID_BUILD_CLEAR:
            case AVIBE_ID_BUILD_JUMP:
            case AVIBE_ID_BUILD_DIAGJUMP:
                AvibeBuildHandle(&build, &workspace, returnID);
                break;

            case AVIBE_ID_SHELL_RUN:
            {
                struct AvibeDocument *doc = AvibeWorkspaceActiveDocument(&workspace);

                AvibeShellRun(&shell, doc != NULL ? doc->path : NULL);
                break;
            }

            case AVIBE_ID_SHELL_STOP:
                AvibeShellAbort(&shell);
                break;

            case AVIBE_ID_SHELL_CLEAR:
                AvibeShellClear(&shell);
                break;

            case MUIV_Application_ReturnID_Quit:
                if (AvibeWorkspaceConfirmQuit(&workspace))
                    running = FALSE;
                break;

            default:
            {
                enum AvibePrefsResult prefsResult =
                    AvibePrefsHandle(&prefsWin, returnID);

                if (prefsResult == AVIBE_PREFS_APPLY)
                {
                    struct AvibeProjectInfo devInfo;

                    /* Projekt: anderer Ordner oeffnen, leerer Ordner schliesst,
                       sonst Name, Make-Befehl, Compiler und Optionen in die
                       Projektdatei. */
                    AvibePrefsDevelopmentInfo(&prefsWin, &devInfo);
                    if (AvibePrefsProjectDir()[0] == '\0')
                    {
                        if (project.dir[0] != '\0')
                            AvibeProjectClose(&project);
                    }
                    else if (strcmp(AvibePrefsProjectDir(), project.dir) != 0)
                    {
                        if (!AvibeProjectOpen(&project, AvibePrefsProjectDir()))
                        {
                            AvibeUiShowMessage(app, prefsWnd, MSG(MSG_PROJECT_FOLDER),
                                               MSG(MSG_THE_PROJECT_FOLDER_CANNOT_BE_2));
                            AvibePrefsSetProjectDir(project.dir);
                        }
                    }
                    else if (!AvibeProjectSetInfo(&project, &devInfo))
                        AvibeUiShowMessage(app, prefsWnd, MSG(MSG_PROJECT_FILE),
                                           MSG(MSG_AVIBE_PROJECT_COULD_NOT_BE));
                    AvibePrefsSetProjectDir(project.dir);
                    AvibePrefsSetProjectInfo(&project.info);
                    AvibePrefsRefreshDevelopment(&prefsWin);

                    AvibeSyntaxApplyAll(&workspace);
                    AvibeApplyPrefs(&workspace, &shell, wnd);
                    AvibeAutosaveSetInterval(
                        &autosave, AvibePrefsGeneral()->autosaveMinutes);
                }
                if (prefsResult != AVIBE_PREFS_NOT_MINE)
                {
                    /* Das neu geoeffnete Hauptfenster darf das
                       Einstellungsfenster nicht verdecken. */
                    AvibePrefsToFront(&prefsWin);

                    /* Die Schriftdialoge blockieren: Warteschlange abgleichen. */
                    if (returnID == AVIBE_ID_PREFS_FONT ||
                        returnID == AVIBE_ID_PREFS_SHELLFONT)
                        AvibeDrainAfterDialog(app, returnID, &sigs,
                                              &pendingReturnID,
                                              &hasPendingReturnID);
                    break;
                }
            }
                if (AvibeTreeOpsHandle(&treeOps, &project, &workspace, returnID))
                    break;
                if (AvibeGotoWinHandle(&gotoWin, &workspace, returnID))
                    break;
                if (AvibeProjSetHandle(&projSet, &project, returnID))
                    break;
                if (AvibeLookupHandle(&lookup, &workspace, returnID))
                    break;
                if (AvibeFindAllHandle(&findAll, &workspace, returnID))
                    break;
                if (AvibeSymListHandle(&symList, &workspace, returnID))
                    break;
                if (AvibeProjectHandle(&project, &workspace, returnID))
                    break;
                if (returnID >= AVIBE_ID_TAB_SELECT &&
                    returnID < AVIBE_ID_TAB_SELECT + AVIBE_MAX_DOCUMENTS)
                    AvibeWorkspaceActivateSlot(&workspace,
                                               returnID - AVIBE_ID_TAB_SELECT);
                else if (returnID >= AVIBE_ID_TAB_CLOSE &&
                         returnID < AVIBE_ID_TAB_CLOSE + AVIBE_MAX_DOCUMENTS)
                    AvibeWorkspaceCloseSlot(&workspace,
                                            returnID - AVIBE_ID_TAB_CLOSE);
                break;
        }

        /*
         * Menue-Ausloeser kommen doppelt an (siehe AvibeDrainAfterDialog): auch bei
         * den neuen Eintraegen (Editor-Komfort, Projekteinstellungen, Zuletzt
         * geoeffnet) den zweiten Auftrag verwerfen, sonst wird z.B. Auskommentieren
         * gleich wieder zurueckgenommen.
         */
        if (running && ((returnID >= AVIBE_MENU_GOTO_LINE &&
            returnID < AVIBE_MENU_RECENT_PROJECT + AVIBE_RECENT_MAX) ||
            returnID == AVIBE_MENU_HELP_GUIDE ||
            returnID == AVIBE_MENU_NAV_BACK || returnID == AVIBE_MENU_NAV_FORWARD))
            AvibeDrainAfterDialog(app, returnID, &sigs,
                                  &pendingReturnID, &hasPendingReturnID);

        /*
         * Aktives Dokument kann gewechselt haben (Reiter, Oeffnen, Schliessen):
         * Editor und Suchstatus nachfuehren, Reiter und Titel abgleichen.
         */
        editor = AvibeWorkspaceActiveEditor(&workspace);
        if (running)
            AvibeWorkspaceRefresh(&workspace);

        /*
         * Statuszeile hier abgleichen: MUIA_AvibeEditor_CursorX und
         * CursorY loesen laut Autodoc keine Benachrichtigung aus, ein Abgleich
         * pro Schleifendurchlauf ist daher der nur verlaessliche Weg.
         */
        if (running && statusText != NULL && editor != NULL)
        {
            struct AvibeDocument *statusDoc = AvibeWorkspaceActiveDocument(&workspace);
            char endAndLanguage[64];

            /* "LF  |  C/C++": Zeilenende und wirksame Syntax-Sprache. */
            snprintf(endAndLanguage, sizeof(endAndLanguage), "%s  |  %s",
                     AvibeDocumentLineEndingName(statusDoc),
                     AvibeSyntaxLanguageName(statusDoc));
            AvibeUiUpdateStatusLine(statusText, editor,
                                  AvibeEditorIsChanged(editor),
                                  endAndLanguage);
        }

        /* Werkzeugleiste: Symbole ausgrauen, die jetzt nichts bewirken. */
        if (running && toolbarBar != NULL)
        {
            ULONG tb = 0, flag = 0;
            struct AvibeDocument *tdoc = AvibeWorkspaceActiveDocument(&workspace);
            ULONG di;

            if (tdoc != NULL && editor != NULL)
            {
                if (AvibeEditorIsChanged(editor) || tdoc->path == NULL)
                    tb |= AVIBE_TB_SAVE;
                flag = 0;
                get(editor, MUIA_AvibeEditor_UndoAvailable, &flag);
                if (flag)
                    tb |= AVIBE_TB_UNDO;
                flag = 0;
                get(editor, MUIA_AvibeEditor_RedoAvailable, &flag);
                if (flag)
                    tb |= AVIBE_TB_REDO;
                flag = 0;
                get(editor, MUIA_AvibeEditor_AreaMarked, &flag);
                if (flag)
                    tb |= AVIBE_TB_SELECTION;
            }
            for (di = 0; di < workspace.count; di++)
                if (AvibeEditorIsChanged(workspace.docs[di]->editor))
                {
                    tb |= AVIBE_TB_SAVE_ALL;
                    break;
                }
            if (project.dir[0] != '\0')
                tb |= AVIBE_TB_PROJECT;
            if (AvibeBuildIsRunning(&build))
                tb |= AVIBE_TB_RUNNING;
            AvibeToolbarUpdate(toolbarBar, tb);
        }

        /* Menues "Zuletzt geoeffnet" nachfuehren (nur wenn sich die Listen aenderten). */
        if (running)
            AvibeRecentRefreshMenu(menustrip);

        /* Klammerpaar am Cursor einrahmen, wenn sich die Cursorposition aenderte. */
        if (running && editor != NULL)
        {
            ULONG cx = 0, cy = 0;

            get(editor, MUIA_AvibeEditor_CursorX, &cx);
            get(editor, MUIA_AvibeEditor_CursorY, &cy);
            if (editor != bracketEditor || cx != bracketX || cy != bracketY)
            {
                bracketEditor = editor;
                bracketX = cx;
                bracketY = cy;
                AvibeEditUpdateBrackets(editor);
            }
        }

        /* Ausgabe laufender Shell-Befehle uebernehmen. */
        AvibeShellPoll(&shell);
        AvibeBuildPoll(&build);

        /* Statuslampe: rot, solange ein Befehl oder Programm laeuft. */
        AvibeUiSetStatusBusy(shell.run != NULL || AvibeBuildIsRunning(&build));

        /* Automatisches Sichern, wenn der Takt abgelaufen ist. */
        AvibeAutosavePoll(&autosave, &workspace);

        /* Syntaxfarben nach Textaenderungen nachfuehren. */
        AvibeSyntaxPoll(&workspace);

        /* Listen Fkt/Str/Sym nachfuehren. */
        AvibeSymListPoll(&symList, &workspace);

        /* Haken im Menue "Syntax-Sprache" folgen dem aktiven Dokument. */
        {
            struct AvibeDocument *langDoc = AvibeWorkspaceActiveDocument(&workspace);
            ULONG choice = langDoc != NULL ? langDoc->languageChoice : 0;

            if (languageItems[0] != NULL && choice != shownLanguage)
            {
                ULONG k;

                for (k = 0; k < AVIBE_MENU_LANG_COUNT; k++)
                    if (languageItems[k] != NULL)
                        set(languageItems[k], MUIA_Menuitem_Checked,
                            k == choice ? TRUE : FALSE);
                shownLanguage = choice;
            }
        }

        if (sigs != 0 && !hasPendingReturnID)
        {
            sigs = Wait(sigs | SIGBREAKF_CTRL_C | AvibeShellSignalMask(&shell) |
                        AvibeBuildSignalMask(&build) |
                        AvibeAutosaveSignalMask(&autosave) |
                        AvibeSyntaxSignalMask() |
                        AvibeSymListSignalMask(&symList));

            if (sigs & SIGBREAKF_CTRL_C)
            {
                if (AvibeWorkspaceConfirmQuit(&workspace))
                    running = FALSE;
            }
        }
    }

cleanup:
    AVIBE_LOG("Aufraeumen beginnt\n");
    if (app != NULL)
    {
        if (!running)
        {
            if (AvibePrefsGeneral()->restoreSession)
                AvibeWorkspaceSaveSession(&workspace);
            AvibePrefsSaveState(&prefsWin, wnd);
            /* Normales Beenden: keine Absturzsicherung mehr noetig. */
            AvibeAutosaveClear();
        }
        MUI_DisposeObject(app);
        AvibeLookupFree(&lookup);
        AvibeWorkspaceFree(&workspace);
    }
    else
    {
        if (wnd != NULL)
            MUI_DisposeObject(wnd);
        else if (layout != NULL)
            MUI_DisposeObject(layout);

        if (menustrip != NULL)
            MUI_DisposeObject(menustrip);
    }

    /* Nach dem Freigeben der MUI-Objekte: Befehl beenden, Klasse loeschen. */
    AvibeShellFree(&shell);
    AvibeBuildFree(&build);
    AvibeFindAllFree(&findAll);
    AvibeSymListFree(&symList);
    AvibeProjectFree(&project);
    AvibeAutosaveFree(&autosave);
    AvibeSyntaxFree();

    if (!AvibeEditorShutdown())
    {
        AVIBE_LOG("FEHLER: AvibeEditor.mcc-Klasse konnte nicht freigegeben werden\n");
        result = 20;
    }

    AvibeSetupClose();
    AvibeToolbarCleanup();
    AvibeLocaleFree();

    AVIBE_LOG("Avibe Coder beendet\n");
#ifdef AVIBE_DEV
    AvibeLogClose();
#endif
    return result;
}
