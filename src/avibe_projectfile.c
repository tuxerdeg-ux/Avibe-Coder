/*
 * Reine Hilfsfunktionen des Projektbaums (siehe avibe_projectfile.h).
 */

#include <string.h>

#include "avibe_projectfile.h"

void AvibeProjectCleanText(char *dest, ULONG size, const char *source)
{
    ULONG length = 0;

    if (size == 0)
        return;

    while (source != NULL && *source != '\0' && length + 1 < size)
    {
        unsigned char c = (unsigned char)*source++;

        if (c >= 32 && c != 127)
            dest[length++] = (char)c;
    }
    dest[length] = '\0';
}

static BOOL KeyIs(const char *line, ULONG keyLength, const char *key)
{
    return strlen(key) == keyLength && strncmp(line, key, keyLength) == 0;
}

void AvibeProjectInfoParse(struct AvibeProjectInfo *info, const char *text,
                           ULONG length)
{
    ULONG pos = 0;

    memset(info, 0, sizeof(*info));

    while (text != NULL && pos < length)
    {
        ULONG end = pos, eq = 0;
        BOOL haveEq = FALSE;
        char value[AVIBE_PROJECT_MAKELEN];
        ULONG valueEnd;

        while (end < length && text[end] != '\n')
        {
            if (!haveEq && text[end] == '=')
            {
                haveEq = TRUE;
                eq = end;
            }
            end++;
        }

        if (haveEq)
        {
            valueEnd = end;
            while (valueEnd > eq + 1 &&
                   (text[valueEnd - 1] == '\r' || text[valueEnd - 1] == ' ' ||
                    text[valueEnd - 1] == '\t'))
                valueEnd--;

            /* Wert in einen Puffer kopieren und von Steuerzeichen befreien. */
            {
                char raw[AVIBE_PROJECT_MAKELEN + 1];
                ULONG n = valueEnd - (eq + 1);

                if (n > AVIBE_PROJECT_MAKELEN)
                    n = AVIBE_PROJECT_MAKELEN;
                memcpy(raw, text + eq + 1, n);
                raw[n] = '\0';
                AvibeProjectCleanText(value, sizeof(value), raw);
            }

            if (KeyIs(text + pos, eq - pos, "name"))
                AvibeProjectCleanText(info->name, sizeof(info->name), value);
            else if (KeyIs(text + pos, eq - pos, "make"))
                AvibeProjectCleanText(info->make, sizeof(info->make), value);
            else if (KeyIs(text + pos, eq - pos, "type"))
                AvibeProjectCleanText(info->type, sizeof(info->type), value);
            else if (KeyIs(text + pos, eq - pos, "target"))
                AvibeProjectCleanText(info->target, sizeof(info->target),
                                      value);
            else if (KeyIs(text + pos, eq - pos, "cflags"))
                AvibeProjectCleanText(info->cflags, sizeof(info->cflags),
                                      value);
            else if (KeyIs(text + pos, eq - pos, "ldflags"))
                AvibeProjectCleanText(info->ldflags, sizeof(info->ldflags),
                                      value);
            else if (KeyIs(text + pos, eq - pos, "compiler"))
                AvibeProjectCleanText(info->compiler, sizeof(info->compiler),
                                      value);
            else if (KeyIs(text + pos, eq - pos, "stdflags"))
                AvibeProjectCleanText(info->stdflags, sizeof(info->stdflags),
                                      value);
            else if (KeyIs(text + pos, eq - pos, "include"))
                AvibeProjectCleanText(info->include, sizeof(info->include),
                                      value);
            else if (KeyIs(text + pos, eq - pos, "exclude"))
                AvibeProjectCleanText(info->exclude, sizeof(info->exclude),
                                      value);
        }

        pos = end + 1;
    }
}

ULONG AvibeProjectInfoFormat(const struct AvibeProjectInfo *info, char *out,
                             ULONG size)
{
    ULONG used = 0;
    ULONG i;
    const char *parts[20];
    ULONG count = 0;

    if (size == 0)
        return 0;

    parts[count++] = "name=";
    parts[count++] = info->name;
    parts[count++] = "\nmake=";
    parts[count++] = info->make;

    /* Die Zusatzschluessel nur schreiben, wenn sie gesetzt sind. */
    if (info->type[0] != '\0')
    {
        parts[count++] = "\ntype=";
        parts[count++] = info->type;
    }
    if (info->target[0] != '\0')
    {
        parts[count++] = "\ntarget=";
        parts[count++] = info->target;
    }
    if (info->cflags[0] != '\0')
    {
        parts[count++] = "\ncflags=";
        parts[count++] = info->cflags;
    }
    if (info->ldflags[0] != '\0')
    {
        parts[count++] = "\nldflags=";
        parts[count++] = info->ldflags;
    }
    if (info->compiler[0] != '\0')
    {
        parts[count++] = "\ncompiler=";
        parts[count++] = info->compiler;
    }
    if (info->stdflags[0] != '\0')
    {
        parts[count++] = "\nstdflags=";
        parts[count++] = info->stdflags;
    }
    if (info->include[0] != '\0')
    {
        parts[count++] = "\ninclude=";
        parts[count++] = info->include;
    }
    if (info->exclude[0] != '\0')
    {
        parts[count++] = "\nexclude=";
        parts[count++] = info->exclude;
    }

    for (i = 0; i < count; i++)
    {
        ULONG n = (ULONG)strlen(parts[i]);

        if (used + n + 2 > size)
            n = size > used + 2 ? size - used - 2 : 0;
        memcpy(out + used, parts[i], n);
        used += n;
    }
    if (used + 2 <= size)
        out[used++] = '\n';
    out[used] = '\0';
    return used;
}

static int Lower(int c)
{
    return (c >= 'A' && c <= 'Z') ? c + 32 : c;
}

int AvibeProjectNameCompare(const char *a, BOOL aIsDir, const char *b,
                            BOOL bIsDir)
{
    if (aIsDir != bIsDir)
        return aIsDir ? -1 : 1;

    while (*a != '\0' && *b != '\0')
    {
        int ca = Lower((unsigned char)*a), cb = Lower((unsigned char)*b);

        if (ca != cb)
            return ca < cb ? -1 : 1;
        a++;
        b++;
    }
    if (*a == '\0' && *b == '\0')
        return strcmp(a, b);   /* gleich: Reihenfolge nach der Schreibweise */
    return *a == '\0' ? -1 : 1;
}

/* TRUE, wenn name auf suffix endet (ohne Beachtung der Gross-/Kleinschreibung). */
static BOOL HasSuffix(const char *name, const char *suffix)
{
    ULONG length = (ULONG)strlen(name);
    ULONG suffixLength = (ULONG)strlen(suffix);
    ULONG i;

    if (length < suffixLength)
        return FALSE;
    for (i = 0; i < suffixLength; i++)
        if (Lower((unsigned char)name[length - suffixLength + i]) !=
            Lower((unsigned char)suffix[i]))
            return FALSE;
    return TRUE;
}

BOOL AvibeProjectSkipName(const char *name)
{
    return HasSuffix(name, ".info") || HasSuffix(name, ".o") ||
           HasSuffix(name, ".d");
}

BOOL AvibeProjectSkipSearchName(const char *name)
{
    return AvibeProjectSkipName(name) || HasSuffix(name, ".bak") ||
           strcmp(name, "build.log") == 0;
}

BOOL AvibeProjectValidName(const char *name)
{
    ULONG length = (ULONG)strlen(name), i;

    if (length == 0 || length > 100 || name[0] == ' ' ||
        name[length - 1] == ' ' || strcmp(name, ".") == 0 ||
        strcmp(name, "..") == 0)
        return FALSE;
    for (i = 0; i < length; i++)
    {
        unsigned char c = (unsigned char)name[i];

        if (c < 32 || c == 127 || c == ':' || c == '/' || c == '"' ||
            c == '#' || c == '?' || c == '*' || c == '(' || c == ')' ||
            c == '|' || c == '%')
            return FALSE;
    }
    return TRUE;
}

BOOL AvibeProjectIsInside(const char *path, const char *folder)
{
    ULONG length = (ULONG)strlen(folder), i;

    while (length > 0 && folder[length - 1] == '/')
        length--;
    if (length == 0 || strlen(path) <= length)
        return FALSE;
    for (i = 0; i < length; i++)
        if (Lower((unsigned char)path[i]) != Lower((unsigned char)folder[i]))
            return FALSE;
    /* "Work:a" liegt in "Work:", sonst muss ein '/' folgen ("Work:ab" nicht in "Work:a"). */
    return folder[length - 1] == ':' || path[length] == '/';
}

void AvibeProjectParentPath(char *out, ULONG size, const char *path)
{
    ULONG length = (ULONG)strlen(path);

    if (size == 0)
        return;
    while (length > 1 && path[length - 1] == '/')
        length--;
    while (length > 0 && path[length - 1] != '/' && path[length - 1] != ':')
        length--;
    if (length > 1 && path[length - 1] == '/')
        length--;                       /* "Work:a/" -> "Work:a" */
    if (length >= size)
        length = size - 1;
    memcpy(out, path, length);
    out[length] = '\0';
}

const char *AvibeProjectBaseName(const char *path)
{
    ULONG length = (ULONG)strlen(path);

    while (length > 0 && path[length - 1] != '/' && path[length - 1] != ':')
        length--;
    return path + length;
}

BOOL AvibeProjectJoinPath(char *out, ULONG size, const char *dir,
                          const char *name)
{
    ULONG length = (ULONG)strlen(dir);
    ULONG nameLength = (ULONG)strlen(name);
    BOOL needSlash = length > 0 && dir[length - 1] != ':' &&
                     dir[length - 1] != '/';

    if (length + (needSlash ? 1 : 0) + nameLength + 1 > size)
        return FALSE;

    memcpy(out, dir, length);
    if (needSlash)
        out[length++] = '/';
    memcpy(out + length, name, nameLength + 1);
    return TRUE;
}

void AvibeProjectFolderName(char *out, ULONG size, const char *dir)
{
    ULONG length = (ULONG)strlen(dir);
    ULONG start = 0, i;

    if (size == 0)
        return;

    /* Abschliessendes '/' und ':' ignorieren. */
    while (length > 0 && (dir[length - 1] == '/' || dir[length - 1] == ':'))
        length--;

    for (i = 0; i < length; i++)
    {
        if (dir[i] == '/' || dir[i] == ':')
            start = i + 1;
    }

    {
        ULONG n = length - start;

        if (n + 1 > size)
            n = size - 1;
        memcpy(out, dir + start, n);
        out[n] = '\0';
    }

    if (out[0] == '\0')
        AvibeProjectCleanText(out, size, dir);
}

BOOL AvibeProjectIsExcluded(const char *path, const char *list)
{
    if (path == NULL || list == NULL)
        return FALSE;

    while (*list != '\0')
    {
        const char *start, *end;
        ULONG n, i;

        while (*list == ' ' || *list == ',')
            list++;
        start = list;
        while (*list != '\0' && *list != ',')
            list++;
        end = list;
        while (end > start && end[-1] == ' ')
            end--;
        while (end > start && end[-1] == '/')
            end--;
        n = (ULONG)(end - start);
        if (n == 0)
            continue;

        for (i = 0; i < n; i++)
            if (path[i] == '\0' || Lower((unsigned char)path[i]) !=
                                       Lower((unsigned char)start[i]))
                break;
        if (i == n && (path[n] == '\0' || path[n] == '/'))
            return TRUE;
    }
    return FALSE;
}

BOOL AvibeProjectIsExcludeCandidate(const char *name)
{
    static const char *const names[] = {
        "tests", "test", "example", "examples", "stub", "stubs", "build",
        "doc", "docs", NULL
    };
    ULONG i, k;

    for (i = 0; name != NULL && names[i] != NULL; i++)
    {
        for (k = 0; names[i][k] != '\0' && name[k] != '\0'; k++)
            if (Lower((unsigned char)name[k]) != names[i][k])
                break;
        if (names[i][k] == '\0' && name[k] == '\0')
            return TRUE;
    }
    return FALSE;
}

BOOL AvibeProjectHasMain(const char *text, ULONG length)
{
    ULONG i;

    for (i = 0; text != NULL && i + 4 <= length; i++)
    {
        ULONG after, before;
        BOOL typed = FALSE;

        if (memcmp(text + i, "main", 4) != 0)
            continue;
        if (i > 0 && (text[i - 1] == '_' || (text[i - 1] >= 'a' && text[i - 1] <= 'z') ||
                      (text[i - 1] >= 'A' && text[i - 1] <= 'Z') ||
                      (text[i - 1] >= '0' && text[i - 1] <= '9')))
            continue;
        after = i + 4;
        while (after < length && (text[after] == ' ' || text[after] == '\t'))
            after++;
        if (after >= length || text[after] != '(')
            continue;

        before = i;
        while (before > 0 && (text[before - 1] == ' ' || text[before - 1] == '\t'))
            before--;
        if (before >= 3 && memcmp(text + before - 3, "int", 3) == 0 &&
            (before == 3 || text[before - 4] == ' ' || text[before - 4] == '\n' ||
             text[before - 4] == '\t' || text[before - 4] == '\r'))
            typed = TRUE;
        else if (before >= 4 && memcmp(text + before - 4, "void", 4) == 0 &&
                 (before == 4 || text[before - 5] == ' ' ||
                  text[before - 5] == '\n' || text[before - 5] == '\t' ||
                  text[before - 5] == '\r'))
            typed = TRUE;
        if (typed)
            return TRUE;
    }
    return FALSE;
}

ULONG AvibeProjectSplitList(const char *list, char *out, ULONG entrySize,
                            ULONG max)
{
    ULONG count = 0;

    while (list != NULL && *list != '\0' && count < max)
    {
        const char *start, *end;
        ULONG n;

        while (*list == ' ' || *list == ',')
            list++;
        start = list;
        while (*list != '\0' && *list != ',')
            list++;
        end = list;
        while (end > start && (end[-1] == ' ' || end[-1] == '/'))
            end--;
        n = (ULONG)(end - start);
        if (n == 0 || n >= entrySize)
            continue;
        memcpy(out + count * entrySize, start, n);
        out[count * entrySize + n] = '\0';
        count++;
    }
    return count;
}
