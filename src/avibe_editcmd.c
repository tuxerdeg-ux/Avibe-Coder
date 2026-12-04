/*
 * Editor-Komfort (siehe avibe_editcmd.h).
 */

#define __USE_INLINE__

#include <exec/types.h>
#include <exec/memory.h>
#include <libraries/mui.h>
#include <mui/AvibeEditor_mcc.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <stdio.h>
#ifdef AVIBE_DEV
#include "avibe_log.h"
#endif
#include <stdlib.h>
#include <string.h>

#include "avibe_editcmd.h"
#include "avibe_editor.h"
#include "avibe_highlight.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"

#define EDIT_UNINDENT_SPACES 4

static BOOL IsWordChar(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_';
}

ULONG AvibeEditLineCount(Object *editor)
{
    ULONG entries = 0;

    if (editor != NULL)
        get(editor, MUIA_AvibeEditor_Prop_Entries, &entries);
    return entries;
}

ULONG AvibeEditCursorLine(Object *editor)
{
    ULONG y = 0;

    if (editor != NULL)
        get(editor, MUIA_AvibeEditor_CursorY, &y);
    return y + 1;
}

void AvibeEditGotoLine(Object *editor, ULONG line)
{
    ULONG count;
    char command[48];

    if (editor == NULL)
        return;
    count = AvibeEditLineCount(editor);
    if (line < 1)
        line = 1;
    if (count > 0 && line > count)
        line = count;

    snprintf(command, sizeof(command), "GOTOLINE %lu", (unsigned long)line);
    DoMethod(editor, MUIM_AvibeEditor_ARexxCmd, command);
}

BOOL AvibeEditFind(Object *editor, CONST_STRPTR text, BOOL backwards,
                   BOOL caseSensitive)
{
    ULONG flags = 0;

    if (editor == NULL || text == NULL || text[0] == '\0')
        return FALSE;

    if (caseSensitive)
        flags |= MUIF_AvibeEditor_Search_CaseSensitive;
    if (backwards)
        flags |= MUIF_AvibeEditor_Search_Backwards;

    if (DoMethod(editor, MUIM_AvibeEditor_Search, text, flags))
        return TRUE;

    /* Umbruch: vorwaerts von oben, rueckwaerts vom Ende her. */
    if (!backwards)
        return DoMethod(editor, MUIM_AvibeEditor_Search, text,
                        flags | MUIF_AvibeEditor_Search_FromTop) ? TRUE : FALSE;

    {
        ULONG count = AvibeEditLineCount(editor);

        if (count == 0)
            return FALSE;
        DoMethod(editor, MUIM_AvibeEditor_ARexxCmd, "POSITION EOF");
        return DoMethod(editor, MUIM_AvibeEditor_Search, text, flags) ? TRUE : FALSE;
    }
}

/* Zeile y (0-basiert) im Text finden; Zeiger auf den Zeilenanfang, Laenge. */
static const char *LineAt(const char *text, ULONG y, ULONG *length)
{
    const char *p = text;
    const char *end;

    while (y > 0)
    {
        const char *nl = strchr(p, '\n');

        if (nl == NULL)
            return NULL;
        p = nl + 1;
        y--;
    }
    end = strchr(p, '\n');
    *length = end != NULL ? (ULONG)(end - p) : (ULONG)strlen(p);
    return p;
}

BOOL AvibeEditWordAtCursor(Object *editor, char *out, ULONG size)
{
    ULONG x = 0, y = 0;
    STRPTR text;
    const char *line;
    ULONG length = 0;
    ULONG start, end;
    BOOL ok = FALSE;

    if (editor == NULL || out == NULL || size < 2)
        return FALSE;
    out[0] = '\0';

    get(editor, MUIA_AvibeEditor_CursorX, &x);
    get(editor, MUIA_AvibeEditor_CursorY, &y);

    text = AvibeEditorExportText(editor);
    if (text == NULL)
        return FALSE;

    line = LineAt(text, y, &length);
    if (line != NULL)
    {
        if (x > length)
            x = length;
        /* Steht der Cursor hinter dem Wort, das Wort davor nehmen. */
        if ((x >= length || !IsWordChar(line[x])) && x > 0 && IsWordChar(line[x - 1]))
            x--;
        if (x < length && IsWordChar(line[x]))
        {
            start = x;
            end = x;
            while (start > 0 && IsWordChar(line[start - 1]))
                start--;
            while (end < length && IsWordChar(line[end]))
                end++;
            if (end - start < size)
            {
                memcpy(out, line + start, end - start);
                out[end - start] = '\0';
                ok = TRUE;
            }
        }
    }
    FreeVec(text);
    return ok;
}

BOOL AvibeEditPrefixAtCursor(Object *editor, char *out, ULONG size)
{
    ULONG x = 0, y = 0, length = 0, start;
    STRPTR text;
    const char *line;
    BOOL ok = FALSE;

    if (editor == NULL || out == NULL || size < 2)
        return FALSE;
    out[0] = '\0';
    get(editor, MUIA_AvibeEditor_CursorX, &x);
    get(editor, MUIA_AvibeEditor_CursorY, &y);
    text = AvibeEditorExportText(editor);
    if (text == NULL)
        return FALSE;
    line = LineAt(text, y, &length);
    if (line != NULL)
    {
        if (x > length)
            x = length;
        start = x;
        while (start > 0 && IsWordChar(line[start - 1]))
            start--;
        if (x > start && x - start < size)
        {
            memcpy(out, line + start, x - start);
            out[x - start] = '\0';
            ok = TRUE;
        }
    }
    FreeVec(text);
    return ok;
}

void AvibeEditInsertText(Object *editor, CONST_STRPTR text)
{
    if (editor != NULL && text != NULL && text[0] != '\0')
        DoMethod(editor, MUIM_AvibeEditor_InsertText, text, MUIV_AvibeEditor_InsertText_Cursor);
}

enum { MODE_INDENT = 0, MODE_UNINDENT, MODE_COMMENT, MODE_UNCOMMENT };

/* Zeilen sy..ey (0-basiert) im Editor durch das Ergebnis der Umwandlung ersetzen. */
static BOOL EditLines(Object *editor, ULONG mode, CONST_STRPTR prefix)
{
    LONG sx = 0, sy = 0, ex = 0, ey = 0;
    ULONG cx = 0, cy = 0;
    BOOL marked;
    STRPTR text;
    const char *first, *lastLine;
    ULONG firstLen, lastLen, i, prefixLen;
    const char *blockStart;
    ULONG blockLen;
    char *out;
    ULONG outLen = 0;
    ULONG lines;
    ULONG newLastLen = 0;
    LONG delta = 0;
    BOOL cursorLineDone = FALSE;

    if (editor == NULL)
        return FALSE;

    get(editor, MUIA_AvibeEditor_CursorX, &cx);
    get(editor, MUIA_AvibeEditor_CursorY, &cy);
    marked = DoMethod(editor, MUIM_AvibeEditor_BlockInfo, &sx, &sy, &ex, &ey) ? TRUE : FALSE;
    if (!marked)
        sy = ey = (LONG)cy;
    else if (ex == 0 && ey > sy)
        ey--;       /* die Zeile, in der die Auswahl nur beginnt, nicht mitnehmen */

    text = AvibeEditorExportText(editor);
    if (text == NULL)
        return FALSE;

    first = LineAt(text, (ULONG)sy, &firstLen);
    lastLine = LineAt(text, (ULONG)ey, &lastLen);
    if (first == NULL || lastLine == NULL)
    {
        FreeVec(text);
        return FALSE;
    }
    blockStart = first;
    blockLen = (ULONG)((lastLine + lastLen) - first);
    lines = (ULONG)(ey - sy) + 1;
    prefixLen = prefix != NULL ? (ULONG)strlen(prefix) : 0;
#ifdef AVIBE_DEV
    AvibeLogEvent("EDIT: markiert", marked ? 1 : 0);
    AvibeLogEvent("EDIT: erste Zeile", (ULONG)sy);
    AvibeLogEvent("EDIT: letzte Zeile", (ULONG)ey);
    AvibeLogEvent("EDIT: Cursorzeile", cy);
#endif

    /* Auskommentieren oder Kommentare entfernen? Entfernen, wenn jede nichtleere Zeile
       schon mit dem Zeichen beginnt. */
    if (mode == MODE_COMMENT)
    {
        BOOL allCommented = TRUE;
        BOOL anyText = FALSE;
        const char *p = blockStart;

        for (i = 0; i < lines; i++)
        {
            ULONG len = 0, k = 0;
            const char *l = LineAt(p, 0, &len);

            while (k < len && (l[k] == ' ' || l[k] == '\t'))
                k++;
            if (k < len)
            {
                anyText = TRUE;
                if (strncmp(l + k, prefix, prefixLen) != 0)
                    allCommented = FALSE;
            }
            p = l + len + 1;
        }
        if (anyText && allCommented)
            mode = MODE_UNCOMMENT;
    }

    out = (char *)malloc(blockLen + lines * (prefixLen + 2) + 16);
    if (out == NULL)
    {
        FreeVec(text);
        return FALSE;
    }

    {
        const char *p = blockStart;

        for (i = 0; i < lines; i++)
        {
            ULONG len = 0;
            const char *l = LineAt(p, 0, &len);
            ULONG k = 0;
            ULONG before = outLen;

            switch (mode)
            {
                case MODE_INDENT:
                    if (len > 0)
                        out[outLen++] = '\t';
                    memcpy(out + outLen, l, len);
                    outLen += len;
                    break;

                case MODE_UNINDENT:
                    if (len > 0 && l[0] == '\t')
                        k = 1;
                    else
                        while (k < len && k < EDIT_UNINDENT_SPACES && l[k] == ' ')
                            k++;
                    memcpy(out + outLen, l + k, len - k);
                    outLen += len - k;
                    break;

                case MODE_COMMENT:
                    while (k < len && (l[k] == ' ' || l[k] == '\t'))
                        k++;
                    if (k < len)
                    {
                        memcpy(out + outLen, l, k);
                        outLen += k;
                        memcpy(out + outLen, prefix, prefixLen);
                        outLen += prefixLen;
                        memcpy(out + outLen, l + k, len - k);
                        outLen += len - k;
                    }
                    else
                    {
                        memcpy(out + outLen, l, len);
                        outLen += len;
                    }
                    break;

                default: /* MODE_UNCOMMENT */
                    while (k < len && (l[k] == ' ' || l[k] == '\t'))
                        k++;
                    if (k < len && strncmp(l + k, prefix, prefixLen) == 0)
                    {
                        ULONG skip = prefixLen;

                        memcpy(out + outLen, l, k);
                        outLen += k;
                        memcpy(out + outLen, l + k + skip, len - k - skip);
                        outLen += len - k - skip;
                    }
                    else
                    {
                        memcpy(out + outLen, l, len);
                        outLen += len;
                    }
                    break;
            }

            if (!cursorLineDone && sy + (LONG)i == (LONG)cy)
            {
                delta = (LONG)(outLen - before) - (LONG)len;
                cursorLineDone = TRUE;
            }
            if (i + 1 < lines)
            {
                out[outLen++] = '\n';
                newLastLen = 0;
            }
            else
                newLastLen = outLen - before;
            p = l + len + 1;
        }
        out[outLen] = '\0';
    }

    set(editor, MUIA_AvibeEditor_Quiet, TRUE);
    DoMethod(editor, MUIM_AvibeEditor_UndoGroup, TRUE);   /* ein Undo-Schritt */

    if (blockLen > 0)
    {
        DoMethod(editor, MUIM_AvibeEditor_MarkText, 0, sy, lastLen, ey);
        DoMethod(editor, MUIM_AvibeEditor_ARexxCmd, "DELETE");
    }
    else
    {
        set(editor, MUIA_AvibeEditor_CursorY, sy);
        set(editor, MUIA_AvibeEditor_CursorX, 0);
    }
    DoMethod(editor, MUIM_AvibeEditor_InsertText, out, MUIV_AvibeEditor_InsertText_Cursor);

    if (marked || lines > 1)
        DoMethod(editor, MUIM_AvibeEditor_MarkText, 0, sy, newLastLen, ey);
    else
    {
        LONG nx = (LONG)cx + delta;

        if (nx < 0)
            nx = 0;
        set(editor, MUIA_AvibeEditor_CursorY, cy);
        set(editor, MUIA_AvibeEditor_CursorX, nx);
    }

    DoMethod(editor, MUIM_AvibeEditor_UndoGroup, FALSE);
    set(editor, MUIA_AvibeEditor_Quiet, FALSE);
    /* Anzeige ausdruecklich auffrischen (der Text hat sich geaendert). */
    DoMethod(editor, MUIM_AvibeEditor_Redraw, MADF_DRAWOBJECT);

    free(out);
    FreeVec(text);
    return TRUE;
}

BOOL AvibeEditIndent(Object *editor, BOOL unindent)
{
    return EditLines(editor, unindent ? MODE_UNINDENT : MODE_INDENT, NULL);
}

CONST_STRPTR AvibeEditCommentPrefix(ULONG language)
{
    switch (language)
    {
        case AVIBE_LANG_C:      return "//";
        case AVIBE_LANG_SHELL:  return ";";
        case AVIBE_LANG_MAKE:   return "#";
        case AVIBE_LANG_ASM:    return ";";
        case AVIBE_LANG_LUA:    return "--";
        case AVIBE_LANG_PYTHON: return "#";
        case AVIBE_LANG_GUIDE:  return "@rem";
        case AVIBE_LANG_HOLLYWOOD: return ";";
        default:                return NULL;   /* ARexx und HTML kennen nur Blockkommentare */
    }
}

BOOL AvibeEditToggleComment(Object *editor, ULONG language)
{
    CONST_STRPTR prefix = AvibeEditCommentPrefix(language);

    if (prefix == NULL)
        return FALSE;
    return EditLines(editor, MODE_COMMENT, prefix);
}

void AvibeEditUpdateBrackets(Object *editor)
{
    if (editor != NULL)
        DoMethod(editor, MUIM_AvibeEditor_MatchBracket, AVIBE_MATCH_MARK, NULL, NULL);
}

BOOL AvibeEditJumpToBracket(Object *editor)
{
    LONG x = 0, y = 0;

    if (editor == NULL)
        return FALSE;
    if (!DoMethod(editor, MUIM_AvibeEditor_MatchBracket, AVIBE_MATCH_MARK, &x, &y))
        return FALSE;
    set(editor, MUIA_AvibeEditor_CursorY, y);
    set(editor, MUIA_AvibeEditor_CursorX, x);
    return TRUE;
}

void AvibeEditSetBookmark(Object *editor, ULONG number)
{
    char command[32];

    if (editor == NULL || number < 1 || number > 3)
        return;
    snprintf(command, sizeof(command), "SETBOOKMARK %lu", (unsigned long)number);
    DoMethod(editor, MUIM_AvibeEditor_ARexxCmd, command);
}

void AvibeEditGotoBookmark(Object *editor, ULONG number)
{
    char command[32];

    if (editor == NULL || number < 1 || number > 3)
        return;
    snprintf(command, sizeof(command), "GOTOBOOKMARK %lu", (unsigned long)number);
    DoMethod(editor, MUIM_AvibeEditor_ARexxCmd, command);
}

#pragma GCC diagnostic pop
