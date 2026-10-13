#define __USE_INLINE__

#include <exec/types.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>
#include <mui/TextEditor_mcc.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <string.h>

#include "avibe_editor.h"
#include "avibe_search.h"
#include "avibe_ui_state.h"

#define AVIBE_SEARCH_WRAP_FLAG (1UL << 31)

static ULONG AvibeSearchGetSettings(const struct AvibeSearchState *state)
{
    ULONG settings = 0;
    ULONG selected = FALSE;
    ULONG mode = 0;

    get(state->caseSensitive, MUIA_Selected, &selected);
    if (selected)
        settings |= MUIF_TextEditor_Search_CaseSensitive;
    get(state->searchMode, MUIA_Radio_Active, &mode);
    if (mode == 1)
        settings |= MUIF_TextEditor_Search_DOSPattern;
    get(state->backwards, MUIA_Selected, &selected);
    if (selected)
        settings |= MUIF_TextEditor_Search_Backwards;
    get(state->wrap, MUIA_Selected, &selected);
    if (selected)
        settings |= AVIBE_SEARCH_WRAP_FLAG;
    return settings;
}

static BOOL AvibeSearchFind(struct AvibeSearchState *state, BOOL next,
                            BOOL showNotFound)
{
    STRPTR searchText = NULL;
    ULONG settings;
    ULONG flags;
    BOOL reverse;
    BOOL shouldWrap;
    BOOL found;

    get(state->findString, MUIA_String_Contents, &searchText);
    if (searchText == NULL || searchText[0] == '\0')
    {
        if (showNotFound)
            AvibeUiShowMessage(state->app, state->parentWindow, "Suchen",
                               "Bitte einen Suchtext eingeben.");
        return FALSE;
    }

    settings = AvibeSearchGetSettings(state);
    flags = settings & ~AVIBE_SEARCH_WRAP_FLAG;
    reverse = (flags & MUIF_TextEditor_Search_Backwards) != 0;
    shouldWrap = (settings & AVIBE_SEARCH_WRAP_FLAG) != 0;
    if (next)
        flags |= MUIF_TextEditor_Search_Next;

    found = (BOOL)DoMethod(state->editor, MUIM_TextEditor_Search, searchText,
                           flags);
    if (!found && shouldWrap)
    {
        if (reverse)
        {
            STRPTR text = AvibeEditorExportText(state->editor);

            if (text != NULL)
            {
                set(state->editor, MUIA_TextEditor_CursorIndex, strlen(text));
                FreeVec(text);
                flags &= ~(ULONG)MUIF_TextEditor_Search_Next;
                found = (BOOL)DoMethod(state->editor, MUIM_TextEditor_Search,
                                       searchText, flags);
            }
        }
        else
        {
            flags &= ~(ULONG)MUIF_TextEditor_Search_Next;
            flags |= MUIF_TextEditor_Search_FromTop;
            found = (BOOL)DoMethod(state->editor, MUIM_TextEditor_Search,
                                   searchText, flags);
        }
    }

    state->lastMatchSearchFlags = settings;
    if (!found && showNotFound)
        AvibeUiShowMessage(state->app, state->parentWindow, "Suchen",
                           "Der Suchtext wurde nicht gefunden.");
    return found;
}

static void AvibeSearchRememberMatch(struct AvibeSearchState *state,
                                     CONST_STRPTR searchText)
{
    strncpy(state->lastSearch, searchText, sizeof(state->lastSearch) - 1);
    state->lastSearch[sizeof(state->lastSearch) - 1] = '\0';
    get(state->editor, MUIA_TextEditor_CursorIndex,
        &state->lastMatchCursorPosition);
}

void AvibeSearchInit(struct AvibeSearchState *state, Object *app,
                     Object *parentWindow, Object *editor,
                     Object *findString, Object *replaceString,
                     Object *caseSensitive, Object *searchMode,
                     Object *backwards, Object *wrap)
{
    if (state == NULL)
        return;

    state->app = app;
    state->parentWindow = parentWindow;
    state->editor = editor;
    state->findString = findString;
    state->replaceString = replaceString;
    state->caseSensitive = caseSensitive;
    state->searchMode = searchMode;
    state->backwards = backwards;
    state->wrap = wrap;
    AvibeSearchReset(state);
}

void AvibeSearchReset(struct AvibeSearchState *state)
{
    if (state == NULL)
        return;

    state->matchSelected = FALSE;
    state->lastMatchCursorPosition = 0;
    state->lastMatchSearchFlags = 0;
    state->lastSearch[0] = '\0';
}

void AvibeSearchNext(struct AvibeSearchState *state)
{
    STRPTR currentSearch = NULL;

    if (state == NULL)
        return;
    state->matchSelected = AvibeSearchFind(state, TRUE, TRUE);
    if (state->matchSelected)
    {
        get(state->findString, MUIA_String_Contents, &currentSearch);
        AvibeSearchRememberMatch(state, currentSearch);
    }
}

void AvibeSearchAction(struct AvibeSearchState *state)
{
    STRPTR currentSearch = NULL;
    ULONG settings;
    BOOL next;

    if (state == NULL)
        return;
    get(state->findString, MUIA_String_Contents, &currentSearch);
    settings = AvibeSearchGetSettings(state);
    next = state->matchSelected && currentSearch != NULL &&
           strcmp(state->lastSearch, currentSearch) == 0 &&
           settings == state->lastMatchSearchFlags;
    state->matchSelected = AvibeSearchFind(state, next, TRUE);
    if (state->matchSelected)
        AvibeSearchRememberMatch(state, currentSearch);
}

void AvibeSearchReplace(struct AvibeSearchState *state)
{
    STRPTR currentSearch = NULL;
    STRPTR replacement = NULL;
    ULONG cursorPosition = 0;

    if (state == NULL)
        return;
    get(state->findString, MUIA_String_Contents, &currentSearch);
    get(state->replaceString, MUIA_String_Contents, &replacement);
    get(state->editor, MUIA_TextEditor_CursorIndex, &cursorPosition);
    if (currentSearch == NULL || currentSearch[0] == '\0')
    {
        AvibeUiShowMessage(state->app, state->parentWindow, "Ersetzen",
                           "Bitte einen Suchtext eingeben.");
        return;
    }

    if (!state->matchSelected || strcmp(state->lastSearch, currentSearch) != 0 ||
        state->lastMatchSearchFlags != AvibeSearchGetSettings(state) ||
        cursorPosition != state->lastMatchCursorPosition)
    {
        state->matchSelected = AvibeSearchFind(state, FALSE, TRUE);
        if (!state->matchSelected)
            return;
        AvibeSearchRememberMatch(state, currentSearch);
    }

    if (!DoMethod(state->editor, MUIM_TextEditor_Replace,
                  replacement == NULL ? "" : replacement, 0))
    {
        state->matchSelected = FALSE;
        AvibeUiShowMessage(state->app, state->parentWindow, "Ersetzen",
                           "Der markierte Treffer konnte nicht ersetzt werden.");
        return;
    }

    state->matchSelected = AvibeSearchFind(state, TRUE, FALSE);
    if (state->matchSelected)
    {
        get(state->editor, MUIA_TextEditor_CursorIndex,
            &state->lastMatchCursorPosition);
    }
}