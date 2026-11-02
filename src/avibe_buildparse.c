/*
 * Auswertung der Build-Ausgabe (siehe avibe_buildparse.h).
 */

#include <string.h>

#include "avibe_buildparse.h"
#include "avibe_projectfile.h"

static BOOL IsDigit(char c)
{
    return c >= '0' && c <= '9';
}

static int Lower(int c)
{
    return (c >= 'A' && c <= 'Z') ? c + 32 : c;
}

/* TRUE, wenn text irgendwo (ohne Beachtung der Schreibweise) needle enthaelt. */
static BOOL Contains(const char *text, const char *needle)
{
    size_t length = strlen(needle);

    for (; *text != '\0'; text++)
    {
        size_t i;

        for (i = 0; i < length; i++)
            if (text[i] == '\0' || Lower((unsigned char)text[i]) !=
                                       Lower((unsigned char)needle[i]))
                break;
        if (i == length)
            return TRUE;
    }
    return FALSE;
}

static void CopyMessage(struct AvibeBuildMessage *out, const char *text)
{
    size_t n = strlen(text);

    while (*text == ' ')
    {
        text++;
        n--;
    }
    if (n >= sizeof(out->message))
        n = sizeof(out->message) - 1;
    memcpy(out->message, text, n);
    out->message[n] = '\0';
}

static BOOL StartsWith(const char *text, const char *prefix)
{
    size_t i;

    for (i = 0; prefix[i] != '\0'; i++)
        if (Lower((unsigned char)text[i]) != Lower((unsigned char)prefix[i]))
            return FALSE;
    return TRUE;
}

/* Zahl ab text lesen; Rueckgabe Anzahl der Ziffern (0 = keine). */
static ULONG ReadNumber(const char *text, ULONG *value)
{
    ULONG n = 0, v = 0;

    while (IsDigit(text[n]) && n < 9)
    {
        v = v * 10 + (ULONG)(text[n] - '0');
        n++;
    }
    *value = v;
    return n;
}

ULONG AvibeBuildParseLine(const char *text, struct AvibeBuildMessage *out)
{
    size_t i, length;
    const char *rest = NULL;

    memset(out, 0, sizeof(*out));
    out->kind = AVIBE_BUILD_PLAIN;
    if (text == NULL)
        return out->kind;

    length = strlen(text);

    /* Ort suchen: erstes ":<Ziffern>:" mit nicht leerem Dateinamen davor. */
    for (i = 1; i < length; i++)
    {
        ULONG line, column = 0, digits, next;

        if (text[i] != ':' || !IsDigit(text[i + 1]))
            continue;
        digits = ReadNumber(text + i + 1, &line);
        next = (ULONG)i + 1 + digits;
        if (text[next] != ':' || line == 0 || i >= AVIBE_BUILD_FILELEN)
            continue;
        rest = text + next + 1;
        digits = IsDigit(rest[0]) ? ReadNumber(rest, &column) : 0;
        if (digits > 0 && rest[digits] == ':')
            rest += digits + 1;
        else
            column = 0;

        memcpy(out->file, text, i);
        out->file[i] = '\0';
        out->line = line;
        out->column = column;
        out->hasLocation = TRUE;
        break;
    }

    /*
     * Ohne Ort im GCC-Format: gdb-Rueckverfolgung ("#2 0x... in f (a=1) at
     * src/main.c:42") und Quelltextverweise in Absturz-Logs ("main.c:42",
     * mit .c/.cpp/.cc/.h/.hpp) erkennen. Das gilt als Hinweis (NOTE).
     */
    if (!out->hasLocation)
    {
        for (i = 1; i + 2 < length; i++)
        {
            ULONG line, digits;
            size_t start;

            if (text[i] != '.')
                continue;
            if (!(StartsWith(text + i, ".c:") || StartsWith(text + i, ".h:") ||
                  StartsWith(text + i, ".cc:") || StartsWith(text + i, ".cpp:") ||
                  StartsWith(text + i, ".hpp:")))
                continue;
            {
                const char *colon = strchr(text + i, ':');

                if (colon == NULL || !IsDigit(colon[1]))
                    continue;
                digits = ReadNumber(colon + 1, &line);
                if (line == 0 || digits == 0)
                    continue;
                /* Dateiname rueckwaerts bis zu einem Leerzeichen, Klammer oder Anfang */
                start = i;
                while (start > 0 && text[start - 1] != ' ' && text[start - 1] != '(' &&
                       text[start - 1] != '\t' && text[start - 1] != '"' && text[start - 1] != '\'')
                    start--;
                if ((size_t)(colon - (text + start)) >= AVIBE_BUILD_FILELEN)
                    continue;
                memcpy(out->file, text + start, (size_t)(colon - (text + start)));
                out->file[colon - (text + start)] = '\0';
                out->line = line;
                out->hasLocation = TRUE;
                out->kind = AVIBE_BUILD_NOTE;
                CopyMessage(out, text);
                return out->kind;
            }
        }
    }

    if (out->hasLocation)
    {
        while (*rest == ' ')
            rest++;
        if (StartsWith(rest, "fatal error:"))
        {
            out->kind = AVIBE_BUILD_ERROR;
            CopyMessage(out, rest + 12);
        }
        else if (StartsWith(rest, "error:"))
        {
            out->kind = AVIBE_BUILD_ERROR;
            CopyMessage(out, rest + 6);
        }
        else if (StartsWith(rest, "warning:"))
        {
            out->kind = AVIBE_BUILD_WARNING;
            CopyMessage(out, rest + 8);
        }
        else if (StartsWith(rest, "note:"))
        {
            out->kind = AVIBE_BUILD_NOTE;
            CopyMessage(out, rest + 5);
        }
        else if (Contains(rest, "undefined reference") ||
                 Contains(rest, "error"))
            out->kind = AVIBE_BUILD_ERROR;
        else
            out->kind = AVIBE_BUILD_NOTE;
        if (out->message[0] == '\0')
            CopyMessage(out, rest);
        return out->kind;
    }

    /* Zeilen ohne Ort: Linker- und make-Fehler erkennen. */
    if (Contains(text, "undefined reference") || Contains(text, "***") ||
        StartsWith(text, "make: ") || Contains(text, "ld returned") ||
        Contains(text, "fatal error") || Contains(text, "No such file") ||
        Contains(text, "command not found") ||
        Contains(text, "Unknown command"))
        out->kind = AVIBE_BUILD_ERROR;
    else if (Contains(text, " warning:"))
        out->kind = AVIBE_BUILD_WARNING;
    CopyMessage(out, text);
    return out->kind;
}

BOOL AvibeBuildResolvePath(char *out, ULONG size, const char *projectDir,
                           const char *file)
{
    while (file[0] == '.' && file[1] == '/')
        file += 2;
    if (strchr(file, ':') != NULL)
    {
        if (strlen(file) + 1 > size)
            return FALSE;
        strcpy(out, file);
        return TRUE;
    }
    return AvibeProjectJoinPath(out, size, projectDir, file);
}
