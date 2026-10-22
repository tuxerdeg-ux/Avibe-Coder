/*
 * avibe.library - Syntax-Highlighting als Interface-Funktionen
 * Copyright 2026 Christian Foltin
 *
 * Duenne Huelle um den Tokenizer in avibe_highlight.c und die Symbolsuche in
 * avibe_symbols.c (Beschreibung der Funktionen: avibe_highlight.h,
 * avibe_symbols.h).
 */

#include <exec/types.h>
#include <interfaces/avibe.h>
#include "avibe_highlight.h"
#include "avibe_symbols.h"

ULONG _avibe_HighlightLine(struct AvibeIFace *Self, ULONG lang,
                           CONST_STRPTR text, ULONG length, ULONG state,
                           struct AvibeToken *tokens, ULONG maxTokens,
                           ULONG *count)
{
    (void)Self;
    return AvibeHighlightLine(lang, text, length, state, tokens, maxTokens,
                              count);
}

ULONG _avibe_HighlightLanguageFromName(struct AvibeIFace *Self,
                                       CONST_STRPTR name)
{
    (void)Self;
    return AvibeHighlightLanguageFromName(name);
}

CONST_STRPTR _avibe_HighlightLanguageName(struct AvibeIFace *Self, ULONG lang)
{
    (void)Self;
    return AvibeHighlightLanguageName(lang);
}

ULONG _avibe_ScanSymbols(struct AvibeIFace *Self, ULONG lang,
                         CONST_STRPTR text, ULONG length,
                         struct AvibeSymbol *out, ULONG max, ULONG *count)
{
    (void)Self;
    return AvibeScanSymbols(lang, text, length, out, max, count);
}
