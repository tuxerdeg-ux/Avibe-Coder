#ifndef AVIBE_SEARCH_H
#define AVIBE_SEARCH_H

#include <exec/types.h>
#include <libraries/mui.h>

struct AvibeSearchState
{
    Object *app;
    Object *parentWindow;
    Object *editor;
    Object *findString;
    Object *replaceString;
    Object *caseSensitive;
    Object *searchMode;
    Object *backwards;
    Object *wrap;
    BOOL matchSelected;
    ULONG lastMatchCursorPosition;
    ULONG lastMatchSearchFlags;
    char lastSearch[121];
};

void AvibeSearchInit(struct AvibeSearchState *state, Object *app,
                     Object *parentWindow, Object *editor,
                     Object *findString, Object *replaceString,
                     Object *caseSensitive, Object *searchMode,
                     Object *backwards, Object *wrap);
void AvibeSearchReset(struct AvibeSearchState *state);
void AvibeSearchNext(struct AvibeSearchState *state);
void AvibeSearchAction(struct AvibeSearchState *state);
void AvibeSearchReplace(struct AvibeSearchState *state);

#endif /* AVIBE_SEARCH_H */