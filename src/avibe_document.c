#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exectags.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <stdio.h>
#include <string.h>

#include "avibe_document.h"
#include "avibe_editor.h"
#include "avibe_file.h"
#include "avibe_log.h"
#include "avibe_prefs.h"
#include "avibe_req.h"
#include "avibe_syntax.h"
#include "avibe_ui_state.h"

static ULONG avibeRevisionCounter = 0;

ULONG AvibeDocumentNextRevision(void)
{
    avibeRevisionCounter++;
    if (avibeRevisionCounter == 0)
        avibeRevisionCounter = 1;
    return avibeRevisionCounter;
}

#define AVIBE_EOL_LF 0UL
#define AVIBE_EOL_CRLF 1UL
#define AVIBE_EOL_CR 2UL

CONST_STRPTR AvibeDocumentLineEndingName(const struct AvibeDocument *doc)
{
    ULONG eol = doc != NULL ? doc->eol : AVIBE_EOL_LF;
    BOOL mixed = doc != NULL ? doc->eolMixed : FALSE;

    switch (eol)
    {
    case AVIBE_EOL_CRLF:
        return mixed ? "CRLF (gemischt)" : "CRLF";
    case AVIBE_EOL_CR:
        return mixed ? "CR (gemischt)" : "CR";
    default:
        return mixed ? "LF (gemischt)" : "LF";
    }
}

BOOL AvibeDocumentSetPath(struct AvibeDocument *doc, CONST_STRPTR path)
{
    STRPTR copy = NULL;

    if (doc == NULL)
        return FALSE;

    if (path != NULL)
    {
        ULONG length = (ULONG)strlen(path) + 1;

        copy = (STRPTR)AllocVecTags(length, AVT_Type, MEMF_PRIVATE, TAG_DONE);
        if (copy == NULL)
            return FALSE;
        CopyMem((APTR)path, copy, length);
    }

    if (doc->path != NULL)
        FreeVec(doc->path);
    doc->path = copy;

    /* Der Dateiname bestimmt die Sprache der Syntaxfaerbung. */
    AvibeSyntaxSetupDocument(doc);
    return TRUE;
}

/* Zeilenende der geladenen Datei bestimmen (haeufigste Art gewinnt). */
void AvibeDocumentDetectEol(struct AvibeDocument *doc, CONST_STRPTR text,
                            ULONG length)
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

    if (doc != NULL)
    {
        doc->eol = best;
        doc->eolMixed = kinds > 1;
    }
}

/*
 * Exportierten Text (LF) ins Zeilenende des Dokuments umwandeln.
 * Rueckgabe: Zielpuffer (bei CRLF neu, der alte wird freigegeben) oder NULL
 * bei Speichermangel (dann bleibt der alte Puffer unveraendert).
 */
static STRPTR AvibeDocumentApplyEol(const struct AvibeDocument *doc,
                                    STRPTR text)
{
    ULONG length = 0;
    ULONG breaks = 0;
    STRPTR result;
    STRPTR dest;
    CONST_STRPTR src;

    if (doc->eol == AVIBE_EOL_LF)
        return text;

    for (src = text; *src != '\0'; src++)
    {
        length++;
        if (*src == '\n')
            breaks++;
    }

    if (doc->eol == AVIBE_EOL_CR)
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

/*
 * Text fuer die Datei aufbereiten (nach den Einstellungen): Leerzeichen und
 * Tabs am Zeilenende entfernen, letzte Zeile mit Zeilenumbruch abschliessen.
 * Der Text im Editor bleibt unveraendert. Rueckgabe: neuer Puffer (der alte
 * wird freigegeben) oder der alte, wenn nichts zu tun ist oder der Speicher
 * fehlt.
 */
static STRPTR AvibeDocumentNormalizeText(STRPTR text, BOOL trim, BOOL finalNewline)
{
    ULONG length;
    STRPTR result;
    STRPTR dest;
    CONST_STRPTR src;

    if (!trim && !finalNewline)
        return text;

    length = (ULONG)strlen(text);
    result = (STRPTR)AllocVecTags(length + 2, AVT_Type, MEMF_PRIVATE, TAG_DONE);
    if (result == NULL)
        return text;

    dest = result;
    src = text;
    while (*src != '\0')
    {
        CONST_STRPTR lineStart = src;
        ULONG lineLength;

        while (*src != '\0' && *src != '\n')
            src++;
        lineLength = (ULONG)(src - lineStart);

        if (trim)
        {
            while (lineLength > 0 && (lineStart[lineLength - 1] == ' ' ||
                                      lineStart[lineLength - 1] == '\t'))
                lineLength--;
        }
        CopyMem((APTR)lineStart, dest, lineLength);
        dest += lineLength;

        if (*src == '\n')
        {
            *dest++ = '\n';
            src++;
        }
    }

    if (finalNewline && dest > result && dest[-1] != '\n')
        *dest++ = '\n';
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

BOOL AvibeDocumentSave(const struct AvibeDocumentContext *context,
                       struct AvibeDocument *doc, BOOL forceDialog)
{
    STRPTR selectedPath = NULL;
    STRPTR replacedPath = NULL;
    CONST_STRPTR targetPath;
    STRPTR text;
    LONG dosError = 0;
    BOOL usingNewPath = FALSE;
    BOOL backedUp = FALSE;

    AVIBE_LOG("SAVE: enter\n");
    AvibeLogEvent("SAVE: forceDialog", (ULONG)forceDialog);

    if (context == NULL || context->app == NULL || context->parentWindow == NULL ||
        doc == NULL || doc->editor == NULL)
    {
        AVIBE_LOG("SAVE: ungueltiger Kontext\n");
        return FALSE;
    }

    targetPath = doc->path;
    if (targetPath == NULL || forceDialog)
    {
        char initialPath[AVIBE_PREFS_DIRLEN + 8];

        /* Ein bekannter Dateiname hat Vorrang; sonst der eingestellte Ordner. */
        if (doc->path != NULL)
            snprintf(initialPath, sizeof(initialPath), "%s", doc->path);
        else
            AvibePrefsInitialPath(initialPath, sizeof(initialPath), NULL);

        AVIBE_LOG("SAVE: Dateidialog oeffnet sich (blockierend)\n");
        if (!AvibeDocumentChooseFile(context, TRUE,
                                     initialPath[0] != '\0' ? initialPath : NULL,
                                     &selectedPath))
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
    text = AvibeEditorExportText(doc->editor);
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
        STRPTR converted = AvibeDocumentApplyEol(doc, text);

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

    {
        const struct AvibeGeneralPrefs *general = AvibePrefsGeneral();

        text = AvibeDocumentNormalizeText(text, general->trimTrailing != 0,
                                          general->finalNewline != 0);
    }

    /* Sicherungskopie: die bisherige Datei wird zu "<datei>.bak". */
    if (AvibePrefsGeneral()->backupOnSave)
    {
        if (AvibeFileExists(targetPath))
        {
            backedUp = AvibeFileBackup(targetPath);
            if (!backedUp)
                AVIBE_LOG("SAVE: Sicherungskopie nicht moeglich, es wird "
                          "trotzdem gespeichert\n");
        }
    }

    AVIBE_LOG("SAVE: AvibeFileWrite startet\n");
    if (!AvibeFileWrite(targetPath, text, &dosError))
    {
        if (backedUp)
            AvibeFileRestoreBackup(targetPath);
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
        replacedPath = doc->path;
        doc->path = selectedPath;
        AVIBE_LOG("SAVE: neuer Dokumentpfad uebernommen\n");
        /* Neuer Dateiname: andere Sprache der Syntaxfaerbung moeglich. */
        AvibeSyntaxSetupDocument(doc);
    }
    AvibeEditorMarkSaved(doc->editor);
    AvibePrefsRememberPath(doc->path);
    if (replacedPath != NULL)
        FreeVec(replacedPath);
    AVIBE_LOG("SAVE: erfolgreich abgeschlossen\n");
    return TRUE;
}

BOOL AvibeDocumentConfirmClose(const struct AvibeDocumentContext *context,
                               struct AvibeDocument *doc)
{
    LONG choice;

    if (context == NULL || doc == NULL)
        return FALSE;
    if (!AvibeEditorIsChanged(doc->editor))
        return TRUE;

    choice = MUI_Request(context->app, context->parentWindow, 0,
                         "Ungespeicherte Aenderungen",
                         "_Speichern|_Verwerfen|*_Abbrechen",
                         "Das Dokument \"%s\" wurde geaendert.\n"
                         "Sollen die Aenderungen gespeichert werden?",
                         doc->label);
    if (choice == 1)
        return AvibeDocumentSave(context, doc, FALSE);

    return choice == 2;
}
