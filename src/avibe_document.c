#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exectags.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include "avibe_document.h"
#include "avibe_editor.h"
#include "avibe_file.h"
#include "avibe_log.h"
#include "avibe_req.h"
#include "avibe_ui_state.h"

#define AVIBE_EOL_LF 0UL
#define AVIBE_EOL_CRLF 1UL
#define AVIBE_EOL_CR 2UL

static ULONG AvibeDocumentEol = AVIBE_EOL_LF;
static BOOL AvibeDocumentEolMixed = FALSE;

CONST_STRPTR AvibeDocumentLineEndingName(void)
{
    switch (AvibeDocumentEol)
    {
    case AVIBE_EOL_CRLF:
        return AvibeDocumentEolMixed ? "CRLF (gemischt)" : "CRLF";
    case AVIBE_EOL_CR:
        return AvibeDocumentEolMixed ? "CR (gemischt)" : "CR";
    default:
        return AvibeDocumentEolMixed ? "LF (gemischt)" : "LF";
    }
}

/* Zeilenende der geladenen Datei bestimmen (haeufigste Art gewinnt). */
static void AvibeDocumentDetectEol(CONST_STRPTR text, ULONG length)
{
    ULONG counts[3] = { 0, 0, 0 };
    ULONG kinds = 0;
    ULONG best = AVIBE_EOL_LF;
    ULONG i;

    for (i = 0; i < length; i++)
    {
        if (text[i] == '\r')
        {
            if (i + 1 < length && text[i + 1] == '\n')
            {
                counts[AVIBE_EOL_CRLF]++;
                i++;
            }
            else
                counts[AVIBE_EOL_CR]++;
        }
        else if (text[i] == '\n')
            counts[AVIBE_EOL_LF]++;
    }

    for (i = 0; i < 3; i++)
    {
        if (counts[i] != 0)
            kinds++;
        if (counts[i] > counts[best])
            best = i;
    }

    AvibeDocumentEol = best;
    AvibeDocumentEolMixed = kinds > 1;
}

/*
 * Exportierten Text (LF) ins Zeilenende des Dokuments umwandeln.
 * Rueckgabe: Zielpuffer (bei CRLF neu, der alte wird freigegeben) oder NULL
 * bei Speichermangel (dann bleibt der alte Puffer unveraendert).
 */
static STRPTR AvibeDocumentApplyEol(STRPTR text)
{
    ULONG length = 0;
    ULONG breaks = 0;
    STRPTR result;
    STRPTR dest;
    CONST_STRPTR src;

    if (AvibeDocumentEol == AVIBE_EOL_LF)
        return text;

    for (src = text; *src != '\0'; src++)
    {
        length++;
        if (*src == '\n')
            breaks++;
    }

    if (AvibeDocumentEol == AVIBE_EOL_CR)
    {
        STRPTR p;
        for (p = text; *p != '\0'; p++)
            if (*p == '\n')
                *p = '\r';
        return text;
    }

    result = (STRPTR)AllocVecTags(length + breaks + 1,
                                  AVT_Type, MEMF_PRIVATE, TAG_DONE);
    if (result == NULL)
        return NULL;

    dest = result;
    for (src = text; *src != '\0'; src++)
    {
        if (*src == '\n')
            *dest++ = '\r';
        *dest++ = *src;
    }
    *dest = '\0';
    FreeVec(text);
    return result;
}

static BOOL AvibeDocumentChooseFile(const struct AvibeDocumentContext *context,
                                    BOOL save, CONST_STRPTR initialPath,
                                    STRPTR *selectedPath)
{
    return AvibeRequestFile(context->app, context->parentWindow, save,
                            initialPath, selectedPath);
}

static void AvibeDocumentRefreshLineNumbers(
    const struct AvibeDocumentContext *context)
{
    ULONG visible = FALSE;

    get(context->lineNumbers, MUIA_ShowMe, &visible);
    if (visible && !AvibeEditorUpdateLineNumbers(context->editor,
                                                  context->lineNumbers))
        AvibeUiShowMessage(context->app, context->parentWindow,
                           "Zeilennummern",
                           "Die Zeilennummern konnten nicht aktualisiert werden.");
}

BOOL AvibeDocumentSave(const struct AvibeDocumentContext *context,
                       STRPTR *documentPath, BOOL forceDialog)
{
    STRPTR selectedPath = NULL;
    STRPTR replacedPath = NULL;
    CONST_STRPTR targetPath;
    STRPTR text;
    LONG dosError = 0;
    BOOL usingNewPath = FALSE;

    AVIBE_LOG("SAVE: enter\n");
    AvibeLogEvent("SAVE: forceDialog", (ULONG)forceDialog);

    if (context == NULL || context->app == NULL || context->parentWindow == NULL ||
        context->editor == NULL || documentPath == NULL)
    {
        AVIBE_LOG("SAVE: ungueltiger Kontext\n");
        return FALSE;
    }

    targetPath = *documentPath;
    if (targetPath == NULL || forceDialog)
    {
        AVIBE_LOG("SAVE: Dateidialog oeffnet sich (blockierend)\n");
        if (!AvibeDocumentChooseFile(context, TRUE, *documentPath, &selectedPath))
        {
            AVIBE_LOG("SAVE: Dateidialog abgebrochen oder fehlgeschlagen\n");
            return FALSE;
        }
        AVIBE_LOG("SAVE: Dateidialog zurueck, Pfad gewaehlt\n");
        targetPath = selectedPath;
        usingNewPath = TRUE;
    }
    else
        AVIBE_LOG("SAVE: kein Dialog, vorhandener Pfad wird verwendet\n");

    AVIBE_LOG("SAVE: Text wird exportiert\n");
    text = AvibeEditorExportText(context->editor);
    if (text == NULL)
    {
        AVIBE_LOG("SAVE: FEHLER Text-Export lieferte NULL\n");
        AvibeUiShowMessage(context->app, context->parentWindow,
                           "Datei speichern",
                           "Der Dokumenttext konnte nicht exportiert werden.");
        if (selectedPath != NULL)
            FreeVec(selectedPath);
        return FALSE;
    }

    {
        STRPTR converted = AvibeDocumentApplyEol(text);

        if (converted == NULL)
        {
            AVIBE_LOG("SAVE: FEHLER Zeilenende-Umwandlung\n");
            AvibeUiShowMessage(context->app, context->parentWindow,
                               "Datei speichern",
                               "Zu wenig Speicher zum Speichern.");
            FreeVec(text);
            if (selectedPath != NULL)
                FreeVec(selectedPath);
            return FALSE;
        }
        text = converted;
    }

    AVIBE_LOG("SAVE: AvibeFileWrite startet\n");
    if (!AvibeFileWrite(targetPath, text, &dosError))
    {
        AvibeLogEvent("SAVE: FEHLER Schreiben, DOS-Fehler", (ULONG)dosError);
        AvibeUiShowFileError(context->app, context->parentWindow,
                             "Die Datei konnte nicht gespeichert werden.",
                             targetPath, dosError);
        FreeVec(text);
        if (selectedPath != NULL)
            FreeVec(selectedPath);
        return FALSE;
    }
    AVIBE_LOG("SAVE: AvibeFileWrite fertig\n");
    FreeVec(text);

    if (usingNewPath)
    {
        replacedPath = *documentPath;
        *documentPath = selectedPath;
        AVIBE_LOG("SAVE: neuer Dokumentpfad uebernommen\n");
    }
    AvibeEditorMarkSaved(context->editor);
    if (replacedPath != NULL)
        FreeVec(replacedPath);
    AVIBE_LOG("SAVE: erfolgreich abgeschlossen\n");
    return TRUE;
}

BOOL AvibeDocumentConfirmReplace(const struct AvibeDocumentContext *context,
                                 STRPTR *documentPath)
{
    LONG choice;

    if (context == NULL || documentPath == NULL)
        return FALSE;
    if (!AvibeEditorIsChanged(context->editor))
        return TRUE;

    choice = MUI_Request(context->app, context->parentWindow, 0,
                         "Ungespeicherte Aenderungen",
                         "_Speichern|_Verwerfen|*_Abbrechen",
                         "Das Dokument wurde geaendert.\n"
                         "Sollen die Aenderungen gespeichert werden?");
    if (choice == 1)
        return AvibeDocumentSave(context, documentPath, FALSE);

    return choice == 2;
}

BOOL AvibeDocumentConfirmQuit(const struct AvibeDocumentContext *context,
                              STRPTR *documentPath)
{
    LONG choice;

    if (context == NULL || documentPath == NULL)
        return FALSE;

    if (AvibeEditorIsChanged(context->editor))
    {
        choice = MUI_Request(context->app, context->parentWindow, 0,
                             "Ungespeicherte Aenderungen",
                             "_Ja|_Nein|*_Abbrechen",
                             "Das Dokument wurde geaendert.\n"
                             "Sollen die Aenderungen gespeichert werden?");
        if (choice == 1)
        {
            if (!AvibeDocumentSave(context, documentPath, FALSE))
                return FALSE;
        }
        else if (choice != 2)
            return FALSE;
    }

    choice = MUI_Request(context->app, context->parentWindow, 0,
                         "Programm beenden", "_Beenden|*_Abbrechen",
                         "Soll Avibe Coder beendet werden?");
    return choice == 1;
}

void AvibeDocumentOpen(const struct AvibeDocumentContext *context,
                       STRPTR *documentPath)
{
    STRPTR selectedPath = NULL;
    STRPTR contents = NULL;
    ULONG length = 0;
    LONG dosError = 0;

    if (context == NULL || documentPath == NULL)
        return;
    if (!AvibeDocumentChooseFile(context, FALSE, *documentPath, &selectedPath))
        return;
    if (!AvibeDocumentConfirmReplace(context, documentPath))
    {
        FreeVec(selectedPath);
        return;
    }
    if (!AvibeFileRead(selectedPath, &contents, &length, &dosError))
    {
        AvibeUiShowFileError(context->app, context->parentWindow,
                             "Die Datei konnte nicht gelesen werden.",
                             selectedPath, dosError);
        FreeVec(selectedPath);
        return;
    }

    if (!AvibeEditorSetText(context->editor, contents))
    {
        AvibeUiShowMessage(context->app, context->parentWindow,
                           "Datei oeffnen",
                           "Der Dokumenttext konnte nicht in den Editor geladen werden.");
        AvibeFileFree(contents);
        FreeVec(selectedPath);
        return;
    }

    AvibeDocumentDetectEol(contents, length);
    AvibeFileFree(contents);
    AvibeDocumentRefreshLineNumbers(context);
    if (*documentPath != NULL)
        FreeVec(*documentPath);
    *documentPath = selectedPath;
}

void AvibeDocumentNew(const struct AvibeDocumentContext *context,
                      STRPTR *documentPath)
{
    if (context == NULL || documentPath == NULL ||
        !AvibeDocumentConfirmReplace(context, documentPath))
        return;

    if (!AvibeEditorSetText(context->editor, ""))
    {
        AvibeUiShowMessage(context->app, context->parentWindow,
                           "Neues Dokument",
                           "Der Editor konnte nicht geleert werden.");
        return;
    }

    AvibeDocumentEol = AVIBE_EOL_LF;
    AvibeDocumentEolMixed = FALSE;
    AvibeDocumentRefreshLineNumbers(context);
    if (*documentPath != NULL)
    {
        FreeVec(*documentPath);
        *documentPath = NULL;
    }
}