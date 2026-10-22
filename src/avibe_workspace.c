#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exectags.h>
#include <dos/dos.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <string.h>

#include "avibe_document.h"
#include "avibe_prefs.h"
#include "avibe_editor.h"
#include "avibe_file.h"
#include "avibe_log.h"
#include "avibe_menu.h"
#include "avibe_req.h"
#include "avibe_ui_state.h"
#include "avibe_workspace.h"

/* ---- Hilfsfunktionen -------------------------------------------------- */

/* Dateiname ohne Laufwerk und Verzeichnis. */
static CONST_STRPTR AvibeWorkspaceFileName(CONST_STRPTR path)
{
    CONST_STRPTR name = path;
    CONST_STRPTR p;

    for (p = path; *p != '\0'; p++)
    {
        if (*p == ':' || *p == '/')
            name = p + 1;
    }
    return name;
}

/* Beschriftung eines Dokuments: Dateiname (oder "Unbenannt N"), bei
   Aenderungen mit angehaengtem Stern. */
static void AvibeWorkspaceBuildLabel(const struct AvibeDocument *doc,
                                     BOOL changed, char *out, ULONG size)
{
    ULONG length = 0;
    CONST_STRPTR name;

    if (doc->path != NULL)
    {
        ULONG limit = size - 3 < 24 ? size - 3 : 24;

        name = AvibeWorkspaceFileName(doc->path);
        while (*name != '\0' && length < limit)
            out[length++] = *name++;
        /* Lange Namen kuerzen, damit die Reiterleiste nicht ausufert. */
        if (*name != '\0' && length >= 3)
        {
            out[length - 1] = '.';
            out[length - 2] = '.';
            out[length - 3] = '.';
        }
    }
    else
    {
        static const char untitled[] = "Unbenannt";
        ULONG i;

        for (i = 0; untitled[i] != '\0'; i++)
            out[length++] = untitled[i];

        if (doc->untitledNo > 1 && doc->untitledNo < 1000)
        {
            char digits[4];
            ULONG count = 0;
            ULONG value = doc->untitledNo;

            out[length++] = ' ';
            do
            {
                digits[count++] = (char)('0' + value % 10);
                value /= 10;
            } while (value != 0 && count < sizeof(digits));
            while (count != 0)
                out[length++] = digits[--count];
        }
    }

    if (changed)
        out[length++] = '*';
    out[length] = '\0';
}

static LONG AvibeWorkspaceIndexOf(const struct AvibeWorkspace *ws,
                                  const struct AvibeDocument *doc)
{
    ULONG i;

    for (i = 0; i < ws->count; i++)
    {
        if (ws->docs[i] == doc)
            return (LONG)i;
    }
    return -1;
}

static LONG AvibeWorkspaceIndexOfSlot(const struct AvibeWorkspace *ws,
                                      LONG slot)
{
    ULONG i;

    for (i = 0; i < ws->count; i++)
    {
        if (ws->docs[i]->slot == slot)
            return (LONG)i;
    }
    return -1;
}

static LONG AvibeWorkspaceFindPath(const struct AvibeWorkspace *ws,
                                   CONST_STRPTR path)
{
    ULONG i;

    for (i = 0; i < ws->count; i++)
    {
        if (ws->docs[i]->path != NULL &&
            AvibeFileIsSame(ws->docs[i]->path, path))
            return (LONG)i;
    }
    return -1;
}

/* ---- Reiter und Seiten ------------------------------------------------- */

static void AvibeWorkspaceActivateIndex(struct AvibeWorkspace *ws, LONG index)
{
    ULONG i;

    if (index < 0 || (ULONG)index >= ws->count)
        return;

    ws->active = index;
    set(ws->pageGroup, MUIA_Group_ActivePage, (ULONG)index);

    for (i = 0; i < ws->count; i++)
    {
        SetAttrs(ws->docs[i]->tabButton,
                 MUIA_NoNotify, TRUE,
                 MUIA_Selected, (ULONG)(i == (ULONG)index ? TRUE : FALSE),
                 TAG_DONE);
    }

    set(ws->window, MUIA_Window_ActiveObject, ws->docs[index]->editor);

    /* Fenstertitel beim naechsten Abgleich neu setzen. */
    ws->titleDoc = NULL;
}

static void AvibeWorkspaceDispose(struct AvibeDocument *doc)
{
    if (doc == NULL)
        return;
    if (doc->tabGroup != NULL)
        MUI_DisposeObject(doc->tabGroup);
    if (doc->layout != NULL)
        MUI_DisposeObject(doc->layout);
    if (doc->path != NULL)
        FreeVec(doc->path);
    FreeVec(doc);
}

/* Neues Dokument mit Editor und Reiter anlegen, in die Oberflaeche
   einfuegen und in den Vordergrund holen. */
static struct AvibeDocument *AvibeWorkspaceCreate(struct AvibeWorkspace *ws)
{
    struct AvibeDocument *doc;
    LONG slot = -1;
    ULONG i;

    if (ws->count >= AVIBE_MAX_DOCUMENTS)
    {
        AvibeUiShowMessage(ws->app, ws->window, "Dokument oeffnen",
                           "Es sind bereits die maximal moegliche Zahl von "
                           "Dokumenten geoeffnet.");
        return NULL;
    }

    for (i = 0; i < AVIBE_MAX_DOCUMENTS; i++)
    {
        if ((ws->slotsUsed & (1UL << i)) == 0)
        {
            slot = (LONG)i;
            break;
        }
    }
    if (slot < 0)
        return NULL;

    doc = (struct AvibeDocument *)AllocVecTags(sizeof(*doc),
                                               AVT_Type, MEMF_PRIVATE,
                                               TAG_DONE);
    if (doc == NULL)
        return NULL;
    memset(doc, 0, sizeof(*doc));
    doc->textRevision = AvibeDocumentNextRevision();
    doc->slot = slot;
    /* Zeilenende neuer Dokumente nach den Einstellungen; beim Oeffnen einer
       Datei wird es aus dem Text erkannt. */
    doc->eol = AvibePrefsGeneral()->newEol != 0 ? 1UL : 0UL;
    /* Kleinste freie Nummer unter den unbenannten Dokumenten. */
    {
        ULONG number = 1;
        ULONG k = 0;

        while (k < ws->count)
        {
            if (ws->docs[k]->path == NULL && ws->docs[k]->untitledNo == number)
            {
                number++;
                k = 0;
            }
            else
                k++;
        }
        doc->untitledNo = number;
    }
    AvibeWorkspaceBuildLabel(doc, FALSE, doc->label, sizeof(doc->label));

    doc->layout = AvibeEditorCreate(&doc->editor);
    if (doc->layout == NULL || doc->editor == NULL)
    {
        AVIBE_LOG("DOC: FEHLER Editor konnte nicht erzeugt werden\n");
        AvibeWorkspaceDispose(doc);
        return NULL;
    }

    doc->tabButton = TextObject,
        ButtonFrame,
        MUIA_Background, MUII_ButtonBack,
        MUIA_Text_Contents, doc->label,
        MUIA_Text_PreParse, "\33c",
        MUIA_InputMode, MUIV_InputMode_Toggle,
        MUIA_HorizWeight, 0,
    End;
    doc->tabClose = TextObject,
        ButtonFrame,
        MUIA_Background, MUII_ButtonBack,
        MUIA_Text_Contents, "x",
        MUIA_Text_PreParse, "\33c",
        MUIA_InputMode, MUIV_InputMode_RelVerify,
        MUIA_HorizWeight, 0,
    End;
    doc->tabGroup = HGroup,
        MUIA_Group_Spacing, 0,
        MUIA_HorizWeight, 0,
        Child, doc->tabButton,
        Child, doc->tabClose,
    End;
    if (doc->tabButton == NULL || doc->tabClose == NULL ||
        doc->tabGroup == NULL)
    {
        /* Scheitert die Gruppe, gibt MUI die uebergebenen Kinder selbst frei;
           deshalb werden tabButton und tabClose hier nicht angefasst. */
        AVIBE_LOG("DOC: FEHLER Reiter konnte nicht erzeugt werden\n");
        doc->tabButton = NULL;
        doc->tabClose = NULL;
        AvibeWorkspaceDispose(doc);
        return NULL;
    }

    DoMethod(doc->tabButton, MUIM_Notify, MUIA_Selected, MUIV_EveryTime,
             ws->app, 2, MUIM_Application_ReturnID,
             AVIBE_ID_TAB_SELECT + slot);
    DoMethod(doc->tabClose, MUIM_Notify, MUIA_Pressed, FALSE,
             ws->app, 2, MUIM_Application_ReturnID,
             AVIBE_ID_TAB_CLOSE + slot);

    AvibeEditorSetLineNumbers(doc->editor, ws->showLineNumbers);
    AvibeEditorSetShowWhitespace(doc->editor, ws->showWhitespace);

    DoMethod(ws->pageGroup, MUIM_Group_InitChange);
    DoMethod(ws->pageGroup, OM_ADDMEMBER, doc->layout);
    DoMethod(ws->pageGroup, MUIM_Group_ExitChange);

    DoMethod(ws->tabsGroup, MUIM_Group_InitChange);
    DoMethod(ws->tabsGroup, OM_ADDMEMBER, doc->tabGroup);
    DoMethod(ws->tabsGroup, MUIM_Group_ExitChange);

    ws->docs[ws->count++] = doc;
    ws->slotsUsed |= 1UL << slot;
    AvibeLogEvent("DOC: Dokument eingefuegt, Anzahl", ws->count);
    AvibeLogEvent("DOC: Slot", (ULONG)slot);

    AvibeWorkspaceActivateIndex(ws, (LONG)ws->count - 1);
    return doc;
}

/* Dokument aus der Oberflaeche entfernen und freigeben. */
static void AvibeWorkspaceRemove(struct AvibeWorkspace *ws, LONG index)
{
    struct AvibeDocument *doc;
    struct AvibeDocument *keep = NULL;
    ULONG i;

    if (index < 0 || (ULONG)index >= ws->count)
        return;
    doc = ws->docs[index];

    if (ws->count > 1)
    {
        if (index == ws->active)
        {
            LONG neighbor = ((ULONG)index + 1 < ws->count) ? index + 1
                                                            : index - 1;

            keep = ws->docs[neighbor];
            AvibeWorkspaceActivateIndex(ws, neighbor);
        }
        else
            keep = ws->docs[ws->active];
    }

    DoMethod(ws->pageGroup, MUIM_Group_InitChange);
    DoMethod(ws->pageGroup, OM_REMMEMBER, doc->layout);
    DoMethod(ws->pageGroup, MUIM_Group_ExitChange);

    DoMethod(ws->tabsGroup, MUIM_Group_InitChange);
    DoMethod(ws->tabsGroup, OM_REMMEMBER, doc->tabGroup);
    DoMethod(ws->tabsGroup, MUIM_Group_ExitChange);

    for (i = (ULONG)index; i + 1 < ws->count; i++)
        ws->docs[i] = ws->docs[i + 1];
    ws->docs[--ws->count] = NULL;
    ws->slotsUsed &= ~(1UL << doc->slot);

    AvibeWorkspaceDispose(doc);

    if (keep != NULL)
    {
        ws->active = AvibeWorkspaceIndexOf(ws, keep);
        AvibeWorkspaceActivateIndex(ws, ws->active);
    }
    else
        ws->active = -1;
    ws->showLineNumbers = AvibePrefsGeneral()->startLineNumbers != 0;
    ws->showWhitespace = AvibePrefsGeneral()->startWhitespace != 0;
}

static BOOL AvibeWorkspaceIsPristine(const struct AvibeDocument *doc)
{
    return doc->path == NULL && !AvibeEditorIsChanged(doc->editor);
}

static BOOL AvibeWorkspaceCloseIndex(struct AvibeWorkspace *ws, LONG index)
{
    struct AvibeDocument *doc;

    if (index < 0 || (ULONG)index >= ws->count)
        return FALSE;
    doc = ws->docs[index];

    /* Das letzte, leere Dokument bleibt einfach stehen. */
    if (ws->count == 1 && AvibeWorkspaceIsPristine(doc))
        return TRUE;

    if (AvibeEditorIsChanged(doc->editor))
    {
        AvibeWorkspaceActivateIndex(ws, index);
        if (!AvibeDocumentConfirmClose(&ws->context, doc))
            return FALSE;
    }

    /* Es bleibt immer mindestens ein Dokument offen. */
    if (ws->count == 1 && AvibeWorkspaceCreate(ws) == NULL)
        return FALSE;

    AvibeWorkspaceRemove(ws, AvibeWorkspaceIndexOf(ws, doc));
    return TRUE;
}

/* ---- oeffentliche Funktionen ------------------------------------------- */

void AvibeWorkspaceInit(struct AvibeWorkspace *ws, Object *app, Object *window,
                        Object *tabsGroup, Object *pageGroup)
{
    memset(ws, 0, sizeof(*ws));
    ws->context.app = app;
    ws->context.parentWindow = window;
    ws->app = app;
    ws->window = window;
    ws->tabsGroup = tabsGroup;
    ws->pageGroup = pageGroup;
    ws->active = -1;
}

void AvibeWorkspaceFree(struct AvibeWorkspace *ws)
{
    ULONG i;

    /* Die MUI-Objekte hat die Anwendung beim Aufraeumen schon freigegeben. */
    for (i = 0; i < ws->count; i++)
    {
        if (ws->docs[i] != NULL)
        {
            if (ws->docs[i]->path != NULL)
                FreeVec(ws->docs[i]->path);
            FreeVec(ws->docs[i]);
            ws->docs[i] = NULL;
        }
    }
    ws->count = 0;
}

struct AvibeDocument *AvibeWorkspaceActiveDocument(struct AvibeWorkspace *ws)
{
    if (ws->active < 0 || (ULONG)ws->active >= ws->count)
        return NULL;
    return ws->docs[ws->active];
}

Object *AvibeWorkspaceActiveEditor(struct AvibeWorkspace *ws)
{
    struct AvibeDocument *doc = AvibeWorkspaceActiveDocument(ws);

    return doc != NULL ? doc->editor : NULL;
}

BOOL AvibeWorkspaceNew(struct AvibeWorkspace *ws)
{
    return AvibeWorkspaceCreate(ws) != NULL;
}

BOOL AvibeWorkspaceOpenPath(struct AvibeWorkspace *ws, CONST_STRPTR path,
                            BOOL quiet)
{
    STRPTR contents = NULL;
    ULONG length = 0;
    LONG dosError = 0;
    LONG existing;
    struct AvibeDocument *doc;

    if (path == NULL || path[0] == '\0')
        return FALSE;

    /* Dieselbe Datei nur einmal oeffnen. */
    existing = AvibeWorkspaceFindPath(ws, path);
    if (existing >= 0)
    {
        AvibeWorkspaceActivateIndex(ws, existing);
        return TRUE;
    }

    if (!AvibeFileRead(path, &contents, &length, &dosError))
    {
        if (!quiet)
            AvibeUiShowFileError(ws->app, ws->window,
                                 "Die Datei konnte nicht gelesen werden.",
                                 path, dosError);
        return FALSE;
    }

    /* Ein unberuehrtes, unbenanntes Dokument wird wiederverwendet. */
    doc = AvibeWorkspaceActiveDocument(ws);
    if (doc == NULL || !AvibeWorkspaceIsPristine(doc))
        doc = AvibeWorkspaceCreate(ws);
    if (doc == NULL)
    {
        AvibeFileFree(contents);
        return FALSE;
    }

    if (!AvibeEditorSetText(doc->editor, contents))
        AvibeUiShowMessage(ws->app, ws->window, "Datei oeffnen",
                           "Der Dokumenttext konnte nicht in den Editor "
                           "geladen werden.");
    AvibeDocumentDetectEol(doc, contents, length);
    AvibeFileFree(contents);

    if (!AvibeDocumentSetPath(doc, path))
        AvibeUiShowMessage(ws->app, ws->window, "Datei oeffnen",
                           "Zu wenig Speicher fuer den Dateipfad.");
    return TRUE;
}

void AvibeWorkspaceOpen(struct AvibeWorkspace *ws)
{
    STRPTR selectedPath = NULL;
    struct AvibeDocument *doc = AvibeWorkspaceActiveDocument(ws);
    char initialPath[AVIBE_PREFS_DIRLEN + 8];

    AvibePrefsInitialPath(initialPath, sizeof(initialPath),
                          doc != NULL ? doc->path : NULL);
    if (!AvibeRequestFile(ws->app, ws->window, FALSE,
                          initialPath[0] != '\0' ? initialPath : NULL,
                          &selectedPath))
        return;

    AvibePrefsRememberPath(selectedPath);
    (void)AvibeWorkspaceOpenPath(ws, selectedPath, FALSE);
    FreeVec(selectedPath);
}

BOOL AvibeWorkspaceSave(struct AvibeWorkspace *ws, BOOL forceDialog)
{
    struct AvibeDocument *doc = AvibeWorkspaceActiveDocument(ws);

    if (doc == NULL)
        return FALSE;
    return AvibeDocumentSave(&ws->context, doc, forceDialog);
}

void AvibeWorkspaceSaveAll(struct AvibeWorkspace *ws)
{
    ULONG i;

    for (i = 0; i < ws->count; i++)
    {
        struct AvibeDocument *doc = ws->docs[i];

        if (!AvibeEditorIsChanged(doc->editor))
            continue;

        /* Ein unbenanntes Dokument fragt nach dem Dateinamen: vorher anzeigen. */
        if (doc->path == NULL)
            AvibeWorkspaceActivateIndex(ws, (LONG)i);
        if (!AvibeDocumentSave(&ws->context, doc, FALSE))
            break;
    }
}

void AvibeWorkspaceActivateSlot(struct AvibeWorkspace *ws, LONG slot)
{
    LONG index = AvibeWorkspaceIndexOfSlot(ws, slot);

    if (index >= 0)
        AvibeWorkspaceActivateIndex(ws, index);
}

void AvibeWorkspaceActivateDocument(struct AvibeWorkspace *ws,
                                    struct AvibeDocument *doc)
{
    LONG index = AvibeWorkspaceIndexOf(ws, doc);

    if (index >= 0)
        AvibeWorkspaceActivateIndex(ws, index);
}

void AvibeWorkspaceCloseSlot(struct AvibeWorkspace *ws, LONG slot)
{
    LONG index = AvibeWorkspaceIndexOfSlot(ws, slot);

    if (index >= 0)
        (void)AvibeWorkspaceCloseIndex(ws, index);
}

void AvibeWorkspaceCloseActive(struct AvibeWorkspace *ws)
{
    if (ws->active >= 0)
        (void)AvibeWorkspaceCloseIndex(ws, ws->active);
}

void AvibeWorkspaceCycle(struct AvibeWorkspace *ws, LONG direction)
{
    LONG next;

    if (ws->count < 2 || ws->active < 0)
        return;

    next = ws->active + direction;
    if (next < 0)
        next = (LONG)ws->count - 1;
    else if ((ULONG)next >= ws->count)
        next = 0;
    AvibeWorkspaceActivateIndex(ws, next);
}

BOOL AvibeWorkspaceConfirmQuit(struct AvibeWorkspace *ws)
{
    ULONG i;
    LONG choice;

    for (i = 0; i < ws->count; i++)
    {
        struct AvibeDocument *doc = ws->docs[i];
        char name[96];

        if (!AvibeEditorIsChanged(doc->editor))
            continue;

        /* Einstellung: Dokumente mit Dateinamen ohne Nachfrage speichern.
           Schlaegt das fehl oder fehlt der Name, wird wie sonst gefragt. */
        if (AvibePrefsGeneral()->saveAllOnQuit && doc->path != NULL &&
            AvibeDocumentSave(&ws->context, doc, FALSE))
            continue;

        AvibeWorkspaceActivateIndex(ws, (LONG)i);
        AvibeWorkspaceBuildLabel(doc, FALSE, name, sizeof(name));
        choice = MUI_Request(ws->app, ws->window, 0,
                             "Ungespeicherte Aenderungen",
                             "_Ja|_Nein|*_Abbrechen",
                             "Das Dokument \"%s\" wurde geaendert.\n"
                             "Sollen die Aenderungen gespeichert werden?",
                             name);
        if (choice == 1)
        {
            if (!AvibeDocumentSave(&ws->context, doc, FALSE))
                return FALSE;
        }
        else if (choice != 2)
            return FALSE;
    }

    choice = MUI_Request(ws->app, ws->window, 0,
                         "Programm beenden", "_Beenden|*_Abbrechen",
                         "Soll Avibe Coder beendet werden?");
    return choice == 1;
}

void AvibeWorkspaceRefresh(struct AvibeWorkspace *ws)
{
    ULONG i;
    struct AvibeDocument *active = AvibeWorkspaceActiveDocument(ws);

    for (i = 0; i < ws->count; i++)
    {
        struct AvibeDocument *doc = ws->docs[i];
        char label[sizeof(doc->label)];

        AvibeWorkspaceBuildLabel(doc, AvibeEditorIsChanged(doc->editor),
                                 label, sizeof(label));
        if (strcmp(label, doc->label) != 0)
        {
            strcpy(doc->label, label);

            /* Neue Breite des Reiters: Gruppe neu anordnen lassen. */
            DoMethod(ws->tabsGroup, MUIM_Group_InitChange);
            set(doc->tabButton, MUIA_Text_Contents, doc->label);
            DoMethod(ws->tabsGroup, MUIM_Group_ExitChange);
        }
    }

    if (active != NULL &&
        (ws->titleDoc != active || strcmp(ws->titleLabel, active->label) != 0))
    {
        ws->titleDoc = active;
        strcpy(ws->titleLabel, active->label);
        AvibeUiUpdateWindowTitle(ws->window, active->path,
                                 AvibeEditorIsChanged(active->editor));
    }
}

void AvibeWorkspaceSetLineNumbers(struct AvibeWorkspace *ws, BOOL show)
{
    ULONG i;

    ws->showLineNumbers = show;
    for (i = 0; i < ws->count; i++)
        AvibeEditorSetLineNumbers(ws->docs[i]->editor, show);
}

void AvibeWorkspaceSetWhitespace(struct AvibeWorkspace *ws, BOOL show)
{
    ULONG i;

    ws->showWhitespace = show;
    for (i = 0; i < ws->count; i++)
        AvibeEditorSetShowWhitespace(ws->docs[i]->editor, show);
}

/* ---- Sitzung merken ---------------------------------------------------- */

/*
 * Dateiformat: erste Zeile = Nummer des aktiven Reiters (ab 0), danach je
 * Zeile der Pfad eines offenen Dokuments. Dokumente ohne Datei werden nicht
 * gemerkt.
 */
BOOL AvibeWorkspaceAddRecovered(struct AvibeWorkspace *ws, CONST_STRPTR path,
                                CONST_STRPTR text)
{
    struct AvibeDocument *doc;

    /* Ein unberuehrtes, unbenanntes Dokument wird wiederverwendet. */
    doc = AvibeWorkspaceActiveDocument(ws);
    if (doc == NULL || !AvibeWorkspaceIsPristine(doc))
        doc = AvibeWorkspaceCreate(ws);
    if (doc == NULL)
        return FALSE;

    if (!AvibeEditorSetText(doc->editor, text))
        return FALSE;
    AvibeDocumentDetectEol(doc, text, (ULONG)strlen(text));
    if (path != NULL && !AvibeDocumentSetPath(doc, path))
        return FALSE;

    /* Der Text weicht von der Datei ab: als geaendert kennzeichnen. */
    set(doc->editor, MUIA_TextEditor_HasChanged, TRUE);
    return TRUE;
}

void AvibeWorkspaceSaveSession(struct AvibeWorkspace *ws)
{
    ULONG size = 16;
    ULONG used = 0;
    ULONG i;
    ULONG activeNo = 0;
    ULONG number = 0;
    STRPTR text;
    LONG dosError = 0;

    for (i = 0; i < ws->count; i++)
    {
        if (ws->docs[i]->path != NULL)
            size += (ULONG)strlen(ws->docs[i]->path) + 1;
    }

    text = (STRPTR)AllocVecTags(size, AVT_Type, MEMF_PRIVATE, TAG_DONE);
    if (text == NULL)
        return;

    /* Platz fuer die Nummer der ersten Zeile; wird unten gesetzt. */
    used = 0;
    for (i = 0; i < ws->count; i++)
    {
        ULONG length;

        if (ws->docs[i]->path == NULL)
            continue;
        if ((LONG)i == ws->active)
            activeNo = number;
        number++;
        length = (ULONG)strlen(ws->docs[i]->path);
        CopyMem(ws->docs[i]->path, text + 8 + used, length);
        used += length;
        text[8 + used++] = '\n';
    }

    /* Erste Zeile: Nummer rechtsbuendig in 7 Stellen, die Leerstellen
       werden beim Lesen uebersprungen. */
    {
        ULONG value = activeNo;
        LONG pos;

        for (pos = 0; pos < 7; pos++)
            text[pos] = ' ';
        pos = 6;
        do
        {
            text[pos--] = (char)('0' + value % 10);
            value /= 10;
        } while (value != 0 && pos >= 0);
        text[7] = '\n';
    }
    text[8 + used] = '\0';

    if (!AvibeFileWrite(AVIBE_SESSION_FILE, text, &dosError))
        AvibeLogEvent("SESSION: Schreiben fehlgeschlagen, DOS-Fehler",
                      (ULONG)dosError);
    FreeVec(text);
}

void AvibeWorkspaceRestoreSession(struct AvibeWorkspace *ws)
{
    STRPTR contents = NULL;
    ULONG length = 0;
    LONG dosError = 0;
    STRPTR p;
    STRPTR end;
    ULONG wanted = 0;
    ULONG number = 0;
    STRPTR activePath = NULL;
    BOOL first = TRUE;

    if (!AvibeFileRead(AVIBE_SESSION_FILE, &contents, &length, &dosError))
        return;

    p = contents;
    end = contents + length;

    while (p < end)
    {
        STRPTR line = p;

        while (p < end && *p != '\n' && *p != '\r')
            p++;
        if (p < end)
            *p++ = '\0';
        else
            *p = '\0';

        if (first)
        {
            /* Nummer des aktiven Reiters. */
            STRPTR q;

            first = FALSE;
            for (q = line; *q != '\0'; q++)
            {
                if (*q >= '0' && *q <= '9')
                    wanted = wanted * 10 + (ULONG)(*q - '0');
            }
            continue;
        }

        if (line[0] == '\0')
            continue;

        if (AvibeWorkspaceOpenPath(ws, line, TRUE) && number == wanted)
            activePath = line;
        number++;
    }

    if (activePath != NULL)
    {
        LONG index = AvibeWorkspaceFindPath(ws, activePath);

        if (index >= 0)
            AvibeWorkspaceActivateIndex(ws, index);
    }

    AvibeFileFree(contents);
}
