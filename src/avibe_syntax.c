#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <libraries/mui.h>
#include <utility/hooks.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <string.h>

#include <interfaces/avibe.h>
#include <avibe_highlight.h>
#include <avibe_symbols.h>
#include <mui/AvibeEditor_mcc.h>
#include "../editor_mcc/include/mui/AvibeEditor_mcc.h"

#include "avibe_debounce.h"
#include "avibe_document.h"
#include "avibe_log.h"
#include "avibe_prefs.h"
#include "avibe_syntax.h"
#include "avibe_workspace.h"
#include "avibe_locale.h"
#include "avibe_msg.h"

/* Pause nach der letzten Aenderung, bevor neu gefaerbt wird. */
#define AVIBE_SYNTAX_DELAY_US 300000UL

static struct
{
    struct Library *library;
    struct AvibeIFace *iface;
    struct AvibeDebounce debounce;
    BOOL debounceOpen;
    BOOL pending;
    ULONG apiMinor;         /* API-Unterversion der geoeffneten Bibliothek */
} syn;

/*
 * Hook des Editors: zerlegt eine Zeile ueber avibe.library. h_Data traegt
 * die Sprache des Dokuments. struct AvibeSyntaxToken (Editor) und
 * struct AvibeToken (Bibliothek) haben denselben Aufbau.
 */
static ULONG AvibeSyntaxHookFunc(struct Hook *hook, Object *editor,
                                 struct AvibeSyntaxMsg *msg)
{
    ULONG count = 0;
    ULONG state;

    (void)editor;
    msg->count = 0;
    if (syn.iface == NULL)
        return 0;

    state = syn.iface->HighlightLine((ULONG)hook->h_Data, msg->text,
                                     msg->length, msg->state,
                                     (struct AvibeToken *)msg->tokens,
                                     msg->maxTokens, &count);
    msg->count = count;
    return state;
}

BOOL AvibeSyntaxInit(void)
{
    struct AvibeVersionInfo info;

    memset(&syn, 0, sizeof(syn));

    syn.library = OpenLibrary("avibe.library", 1);
    if (syn.library == NULL)
    {
        AVIBE_LOG("SYNTAX: avibe.library nicht gefunden, keine Syntaxfaerbung\n");
        return FALSE;
    }

    syn.iface = (struct AvibeIFace *)GetInterface(syn.library, "main", 1, NULL);
    if (syn.iface == NULL)
    {
        AVIBE_LOG("SYNTAX: Interface main von avibe.library fehlt\n");
        CloseLibrary(syn.library);
        syn.library = NULL;
        return FALSE;
    }

    memset(&info, 0, sizeof(info));
    if (!syn.iface->GetVersionInfo(&info, sizeof(info)) ||
        info.avi_APIMajor != 1 || info.avi_APIMinor < 1)
    {
        AVIBE_LOG("SYNTAX: avibe.library zu alt (API 1.1 noetig), "
                  "keine Syntaxfaerbung\n");
        DropInterface((struct Interface *)syn.iface);
        CloseLibrary(syn.library);
        syn.iface = NULL;
        syn.library = NULL;
        return FALSE;
    }

    syn.apiMinor = info.avi_APIMinor;
    AvibeLogEvent("SYNTAX: avibe.library geoeffnet, Revision",
                  info.avi_LibraryRevision);
    if (syn.apiMinor < 2)
        AVIBE_LOG("SYNTAX: avibe.library ohne Symbolsuche (API 1.2 noetig), "
                  "Listen Fkt/Str/Sym bleiben leer\n");
    syn.debounceOpen = AvibeDebounceOpen(&syn.debounce);
    if (!syn.debounceOpen)
        AVIBE_LOG("SYNTAX: Zeitgeber fehlt, Farben ohne Pause nachgefuehrt\n");
    return TRUE;
}

void AvibeSyntaxFree(void)
{
    if (syn.debounceOpen)
        AvibeDebounceClose(&syn.debounce);
    syn.debounceOpen = FALSE;
    syn.pending = FALSE;

    if (syn.iface != NULL)
        DropInterface((struct Interface *)syn.iface);
    if (syn.library != NULL)
        CloseLibrary(syn.library);
    syn.iface = NULL;
    syn.library = NULL;
}

BOOL AvibeSyntaxAvailable(void)
{
    return syn.iface != NULL;
}

BOOL AvibeSyntaxSymbolsAvailable(void)
{
    return syn.iface != NULL && syn.apiMinor >= 2;
}

ULONG AvibeSyntaxScanSymbols(ULONG lang, CONST_STRPTR text, ULONG length,
                             struct AvibeSymbol *out, ULONG max, ULONG *count)
{
    if (count != NULL)
        *count = 0;
    if (!AvibeSyntaxSymbolsAvailable())
        return 0;
    return syn.iface->ScanSymbols(lang, text, length, out, max, count);
}

CONST_STRPTR AvibeSyntaxLanguageName(const struct AvibeDocument *doc)
{
    if (syn.iface == NULL || doc == NULL || !AvibePrefsSyntaxEnabled())
        return MSG(MSG_TEXT_2);
    return syn.iface->HighlightLanguageName(doc->language);
}

void AvibeSyntaxSetupDocument(struct AvibeDocument *doc)
{
    ULONG lang = AVIBE_LANG_NONE;

    if (doc == NULL || doc->editor == NULL)
        return;

    if (syn.iface != NULL && AvibePrefsSyntaxEnabled())
    {
        if (doc->languageChoice > 0)
            lang = doc->languageChoice - 1;        /* ausdruecklich gewaehlt */
        else if (doc->path != NULL)
            lang = syn.iface->HighlightLanguageFromName(doc->path);
        if (lang >= AVIBE_LANG_COUNT)
            lang = AVIBE_LANG_NONE;
    }
    doc->language = lang;
    doc->syntaxDirty = FALSE;

    if (lang == AVIBE_LANG_NONE)
    {
        /* Keine Faerbung: Hook entfernen und vorhandene Farben loeschen. */
        set(doc->editor, MUIA_AvibeEditor_SyntaxHook, 0);
        DoMethod(doc->editor, MUIM_AvibeEditor_Colorize);
        return;
    }

    memset(&doc->syntaxHook, 0, sizeof(doc->syntaxHook));
    doc->syntaxHook.h_Entry = (HOOKFUNC)AvibeSyntaxHookFunc;
    doc->syntaxHook.h_Data = (APTR)lang;

    set(doc->editor, MUIA_AvibeEditor_SyntaxColors,
        (ULONG)AvibePrefsSyntaxTable());
    set(doc->editor, MUIA_AvibeEditor_SyntaxHook, (ULONG)&doc->syntaxHook);
    DoMethod(doc->editor, MUIM_AvibeEditor_Colorize);
}

void AvibeSyntaxApplyAll(struct AvibeWorkspace *ws)
{
    ULONG i;

    for (i = 0; i < ws->count; i++)
        AvibeSyntaxSetupDocument(ws->docs[i]);
}

void AvibeSyntaxPoll(struct AvibeWorkspace *ws)
{
    ULONG i;
    BOOL due = FALSE;

    if (syn.iface == NULL)
        return;

    /*
     * Textaenderung erkennen: MUIA_AvibeEditor_ContentsChanged wird bei jeder
     * Aenderung TRUE. Hier zuruecksetzen, damit die naechste Aenderung wieder
     * erkannt wird (ohne Benachrichtigung).
     */
    for (i = 0; i < ws->count; i++)
    {
        struct AvibeDocument *doc = ws->docs[i];
        ULONG changed = 0;

        if (doc == NULL || doc->editor == NULL || doc->language == AVIBE_LANG_NONE)
            continue;

        GetAttr(MUIA_AvibeEditor_ContentsChanged, doc->editor, &changed);
        if (changed)
        {
            SetAttrs(doc->editor, MUIA_NoNotify, TRUE,
                     MUIA_AvibeEditor_ContentsChanged, FALSE, TAG_DONE);
            doc->syntaxDirty = TRUE;
            doc->textRevision = AvibeDocumentNextRevision();
            if (syn.debounceOpen)
                AvibeDebounceRestart(&syn.debounce, AVIBE_SYNTAX_DELAY_US);
            syn.pending = TRUE;
        }
    }

    if (!syn.pending)
        return;

    if (syn.debounceOpen)
        due = AvibeDebounceElapsed(&syn.debounce, ~0UL);
    else
        due = TRUE;
    if (!due)
        return;

    syn.pending = FALSE;
    for (i = 0; i < ws->count; i++)
    {
        struct AvibeDocument *doc = ws->docs[i];

        if (doc != NULL && doc->syntaxDirty && doc->editor != NULL)
        {
            doc->syntaxDirty = FALSE;
            DoMethod(doc->editor, MUIM_AvibeEditor_Colorize);
        }
    }
}

ULONG AvibeSyntaxSignalMask(void)
{
    if (!syn.debounceOpen)
        return 0;
    return AvibeDebounceSignalMask(&syn.debounce);
}
