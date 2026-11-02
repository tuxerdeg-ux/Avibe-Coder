/*
 * Namensverzeichnis (siehe avibe_defindex.h).
 */

#include <stdlib.h>
#include <string.h>

#include "avibe_defindex.h"

struct AvibeDefBlock
{
    struct AvibeDefBlock *next;
    struct AvibeDefEntry entries[AVIBE_DEF_BLOCK];
};

static int IsIdStart(int c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static int IsId(int c)
{
    return IsIdStart(c) || (c >= '0' && c <= '9');
}

static ULONG Hash(const char *name)
{
    ULONG h = 5381;

    while (*name)
        h = h * 33 + (unsigned char)*name++;
    return h % AVIBE_DEF_BUCKETS;
}

void AvibeDefIndexInit(struct AvibeDefIndex *idx)
{
    memset(idx, 0, sizeof(*idx));
    idx->used = AVIBE_DEF_BLOCK;   /* erzwingt beim ersten Eintrag einen neuen Block */
}

void AvibeDefIndexFree(struct AvibeDefIndex *idx)
{
    struct AvibeDefBlock *b = idx->blocks;
    ULONG i;

    while (b != NULL)
    {
        struct AvibeDefBlock *next = b->next;

        free(b);
        b = next;
    }
    for (i = 0; i < idx->fileCount; i++)
        free(idx->files[i]);
    free(idx->files);
    AvibeDefIndexInit(idx);
}

ULONG AvibeDefIndexAddFile(struct AvibeDefIndex *idx, const char *path)
{
    char *copy;

    if (idx->fileCount == idx->fileCap)
    {
        ULONG cap = idx->fileCap ? idx->fileCap * 2 : 256;
        char **grown = (char **)realloc(idx->files, cap * sizeof(char *));

        if (grown == NULL)
            return (ULONG)-1;
        idx->files = grown;
        idx->fileCap = cap;
    }
    copy = (char *)malloc(strlen(path) + 1);
    if (copy == NULL)
        return (ULONG)-1;
    strcpy(copy, path);
    idx->files[idx->fileCount] = copy;
    return idx->fileCount++;
}

const char *AvibeDefIndexFilePath(const struct AvibeDefIndex *idx, ULONG file)
{
    return file < idx->fileCount ? idx->files[file] : NULL;
}

static void Add(struct AvibeDefIndex *idx, ULONG file, ULONG line, UWORD kind,
                const char *name, ULONG length)
{
    struct AvibeDefEntry *e;
    ULONG h;

    if (length == 0)
        return;
    if (length >= AVIBE_DEF_NAMELEN)
        length = AVIBE_DEF_NAMELEN - 1;

    if (idx->used >= AVIBE_DEF_BLOCK)
    {
        struct AvibeDefBlock *b = (struct AvibeDefBlock *)malloc(sizeof(*b));

        if (b == NULL)
            return;
        b->next = idx->blocks;
        idx->blocks = b;
        idx->used = 0;
    }
    e = &idx->blocks->entries[idx->used++];
    e->file = file;
    e->line = line;
    e->kind = kind;
    memcpy(e->name, name, length);
    e->name[length] = '\0';

    /* Am Ende des Buckets anhaengen: Reihenfolge des Einlesens bleibt. */
    h = Hash(e->name);
    e->next = NULL;
    if (idx->bucket[h] == NULL)
        idx->bucket[h] = e;
    else
    {
        struct AvibeDefEntry *t = idx->bucket[h];

        while (t->next != NULL)
            t = t->next;
        t->next = e;
    }
    idx->entryCount++;
}

static const char *SkipSpace(const char *p, const char *end)
{
    while (p < end && (*p == ' ' || *p == '\t'))
        p++;
    return p;
}

static int WordIs(const char *p, const char *end, const char *word)
{
    size_t n = strlen(word);

    return (size_t)(end - p) >= n && memcmp(p, word, n) == 0 &&
           (p + n == end || !IsId((unsigned char)p[n]));
}

/* Ist word ein Schluesselwort, das vor "(" keine Funktionsdefinition ankuendigt? */
static int IsControlWord(const char *p, ULONG n)
{
    static const char *const words[] = {
        "if", "while", "for", "switch", "return", "sizeof", "else", "do",
        "case", "defined", "typeof", "__attribute__", "__asm__", "asm", NULL
    };
    int i;

    for (i = 0; words[i] != NULL; i++)
        if (strlen(words[i]) == n && memcmp(words[i], p, n) == 0)
            return 1;
    return 0;
}

void AvibeDefIndexScan(struct AvibeDefIndex *idx, ULONG file,
                       const char *text, ULONG length)
{
    const char *end = text + length;
    const char *p = text;
    ULONG lineNo = 0;
    int inComment = 0;
    long depth = 0;
    int inTypedef = 0;

    while (p < end)
    {
        const char *eol = memchr(p, '\n', (size_t)(end - p));
        const char *lineEnd = eol != NULL ? eol : end;
        const char *q;
        char clean[1024];
        ULONG n = 0;

        lineNo++;

        /* Kommentare und Zeichenketten durch Leerzeichen ersetzen (Zeile fuer Zeile). */
        for (q = p; q < lineEnd && n < sizeof(clean) - 1; q++)
        {
            if (inComment)
            {
                if (*q == '*' && q + 1 < lineEnd && q[1] == '/')
                {
                    inComment = 0;
                    q++;
                }
                clean[n++] = ' ';
            }
            else if (*q == '/' && q + 1 < lineEnd && q[1] == '*')
            {
                inComment = 1;
                q++;
                clean[n++] = ' ';
                clean[n++] = ' ';
                if (n >= sizeof(clean) - 1)
                    break;
            }
            else if (*q == '/' && q + 1 < lineEnd && q[1] == '/')
                break;
            else if (*q == '"' || *q == '\'')
            {
                char quote = *q;

                clean[n++] = ' ';
                for (q++; q < lineEnd && *q != quote && n < sizeof(clean) - 1; q++)
                {
                    if (*q == '\\' && q + 1 < lineEnd)
                        q++;
                    clean[n++] = ' ';
                }
            }
            else if (*q == '\r')
                clean[n++] = ' ';
            else
                clean[n++] = *q;
        }
        clean[n] = '\0';

        {
            const char *s = clean;
            const char *e = clean + n;
            const char *w;

            s = SkipSpace(s, e);

            if (s < e && *s == '#')
            {
                s = SkipSpace(s + 1, e);
                if (WordIs(s, e, "define"))
                {
                    s = SkipSpace(s + 6, e);
                    w = s;
                    while (s < e && IsId((unsigned char)*s))
                        s++;
                    if (s > w && IsIdStart((unsigned char)*w))
                        Add(idx, file, lineNo, AVIBE_DEF_MACRO, w, (ULONG)(s - w));
                }
            }
            else if (s < e)
            {
                /* struct/union/enum Name { oder Name am Zeilenende */
                const char *ts = s;

                if (WordIs(ts, e, "typedef"))
                    ts = SkipSpace(ts + 7, e);

                if (depth <= 1 &&
                    (WordIs(ts, e, "struct") || WordIs(ts, e, "union") || WordIs(ts, e, "enum") ||
                     WordIs(ts, e, "class")))
                {
                    const char *t = ts;

                    while (t < e && IsId((unsigned char)*t))
                        t++;
                    t = SkipSpace(t, e);
                    w = t;
                    while (t < e && IsId((unsigned char)*t))
                        t++;
                    if (t > w && IsIdStart((unsigned char)*w))
                    {
                        const char *after = SkipSpace(t, e);

                        if (after == e || *after == '{' || *after == ':')
                            Add(idx, file, lineNo, AVIBE_DEF_TYPE, w, (ULONG)(t - w));
                    }
                }

                if (WordIs(s, e, "typedef"))
                    inTypedef = 1;

                /* "} Name;" schliesst ein typedef struct ab. */
                if (*s == '}')
                {
                    const char *t = SkipSpace(s + 1, e);

                    w = t;
                    while (t < e && IsId((unsigned char)*t))
                        t++;
                    if (t > w && inTypedef && depth <= 1 &&
                        *SkipSpace(t, e) == ';')
                        Add(idx, file, lineNo, AVIBE_DEF_TYPE, w, (ULONG)(t - w));
                }
                else if (inTypedef && depth == 0 && memchr(s, ';', (size_t)(e - s)) != NULL)
                {
                    /* typedef ... Name;  oder typedef ... (*Name)(...); */
                    const char *semi = memchr(s, ';', (size_t)(e - s));
                    const char *t = semi;
                    const char *paren = strstr(s, "(*");

                    if (paren != NULL && paren < semi)
                    {
                        w = paren + 2;
                        t = w;
                        while (t < semi && IsId((unsigned char)*t))
                            t++;
                        if (t > w)
                            Add(idx, file, lineNo, AVIBE_DEF_TYPE, w, (ULONG)(t - w));
                    }
                    else
                    {
                        const char *last = NULL;
                        const char *u = s;

                        /* letztes Wort vor dem Semikolon (ohne [..]) */
                        while (u < semi)
                        {
                            if (IsIdStart((unsigned char)*u))
                            {
                                const char *start = u;

                                while (u < semi && IsId((unsigned char)*u))
                                    u++;
                                last = start;
                                t = u;
                            }
                            else if (*u == '[')
                                break;
                            else
                                u++;
                        }
                        if (last != NULL)
                            Add(idx, file, lineNo, AVIBE_DEF_TYPE, last, (ULONG)(t - last));
                    }
                    inTypedef = 0;
                }
                else if (depth == 0 && !inTypedef && *s != '}' && *s != '{')
                {
                    /* Funktion: Typ ... Name( am Zeilenanfang (Tiefe 0) */
                    const char *par = memchr(s, '(', (size_t)(e - s));

                    if (par != NULL && par > s)
                    {
                        const char *t = par;

                        while (t > s && t[-1] == ' ')
                            t--;
                        w = t;
                        while (w > s && IsId((unsigned char)w[-1]))
                            w--;
                        if (t > w && IsIdStart((unsigned char)*w) && w > s &&
                            !IsControlWord(w, (ULONG)(t - w)))
                        {
                            /* davor muss ein Typ stehen (Wort, *, ) oder ,) */
                            const char *b = w;

                            while (b > s && b[-1] == ' ')
                                b--;
                            if (b > s && (IsId((unsigned char)b[-1]) || b[-1] == '*'))
                                Add(idx, file, lineNo, AVIBE_DEF_FUNCTION, w, (ULONG)(t - w));
                        }
                    }
                }

                /* Interface-Methode: ... (*Name)( in einer Struktur */
                if (depth >= 1)
                {
                    const char *m = strstr(s, "(*");

                    if (m != NULL)
                    {
                        const char *t = m + 2;

                        w = t;
                        while (t < e && IsId((unsigned char)*t))
                            t++;
                        if (t > w && t < e && *t == ')' && IsIdStart((unsigned char)*w))
                            Add(idx, file, lineNo, AVIBE_DEF_FUNCTION, w, (ULONG)(t - w));
                    }
                }
            }
        }

        /* Klammertiefe nachfuehren (ohne Kommentare/Zeichenketten). */
        for (q = clean; *q; q++)
        {
            if (*q == '{')
                depth++;
            else if (*q == '}' && depth > 0)
                depth--;
        }
        if (depth == 0 && inTypedef)
        {
            /* typedef ohne Semikolon in der Zeile: erst am Ende zurueckstellen */
            if (memchr(clean, ';', n) != NULL)
                inTypedef = 0;
        }

        p = lineEnd + 1;
    }
}

void AvibeDefIndexScanDoc(struct AvibeDefIndex *idx, ULONG file,
                          const char *text, ULONG length)
{
    const char *end = text + length;
    const char *p = text;
    ULONG lineNo = 0;

    while (p < end)
    {
        const char *eol = memchr(p, '\n', (size_t)(end - p));
        const char *lineEnd = eol != NULL ? eol : end;
        const char *q = p;

        lineNo++;
        if (q < lineEnd && *q == '\f')
            q++;
        /* lib/Name  lib/Name */
        {
            const char *a = q;
            const char *slash;

            while (q < lineEnd && (IsId((unsigned char)*q) || *q == '.' || *q == '-'))
                q++;
            if (q > a && q < lineEnd && *q == '/')
            {
                slash = q;
                q++;
                {
                    const char *name = q;

                    while (q < lineEnd && (IsId((unsigned char)*q) || *q == '.'))
                        q++;
                    if (q > name)
                    {
                        const char *nameEnd = q;
                        const char *r = q;

                        while (r < lineEnd && (*r == ' ' || *r == '\t'))
                            r++;
                        /* die Zeile wiederholt "lib/Name" */
                        if (r > nameEnd && (size_t)(lineEnd - r) >= (size_t)(nameEnd - a) &&
                            memcmp(r, a, (size_t)(nameEnd - a)) == 0)
                            Add(idx, file, lineNo, AVIBE_DEF_DOC, name, (ULONG)(nameEnd - name));
                    }
                }
                (void)slash;
            }
        }
        p = lineEnd + 1;
    }
}

ULONG AvibeDefIndexFind(const struct AvibeDefIndex *idx, const char *name,
                        const struct AvibeDefEntry **out, ULONG max)
{
    const struct AvibeDefEntry *e;
    ULONG n = 0;

    for (e = idx->bucket[Hash(name)]; e != NULL && n < max; e = e->next)
        if (strcmp(e->name, name) == 0)
            out[n++] = e;
    return n;
}

static int CompareNames(const void *a, const void *b)
{
    return strcmp((const char *)a, (const char *)b);
}

ULONG AvibeDefIndexComplete(const struct AvibeDefIndex *idx, const char *prefix,
                            char names[][AVIBE_DEF_NAMELEN], ULONG max)
{
    size_t plen = strlen(prefix);
    ULONG n = 0, i, w;

    for (i = 0; i < AVIBE_DEF_BUCKETS; i++)
    {
        const struct AvibeDefEntry *e;

        for (e = idx->bucket[i]; e != NULL; e = e->next)
        {
            if (e->kind == AVIBE_DEF_DOC)
                continue;
            if (strncmp(e->name, prefix, plen) == 0 && e->name[plen] != '\0')
            {
                if (n < max)
                    strcpy(names[n++], e->name);
            }
        }
    }
    qsort(names, n, AVIBE_DEF_NAMELEN, CompareNames);
    for (i = 0, w = 0; i < n; i++)
        if (w == 0 || strcmp(names[w - 1], names[i]) != 0)
        {
            if (w != i)
                strcpy(names[w], names[i]);
            w++;
        }
    return w;
}

void AvibeDefIndexAddWords(struct AvibeDefIndex *idx, ULONG file, const char *text,
                           ULONG length, ULONG minLen, ULONG maxWords)
{
    const char *p = text;
    const char *end = text + length;
    ULONG added = 0;

    while (p < end && added < maxWords)
    {
        if (IsIdStart((unsigned char)*p))
        {
            const char *w = p;
            const struct AvibeDefEntry *dummy[1];
            char name[AVIBE_DEF_NAMELEN];
            ULONG n;

            while (p < end && IsId((unsigned char)*p))
                p++;
            n = (ULONG)(p - w);
            if (n >= minLen && n < AVIBE_DEF_NAMELEN)
            {
                memcpy(name, w, n);
                name[n] = '\0';
                if (AvibeDefIndexFind(idx, name, dummy, 1) == 0)
                {
                    Add(idx, file, 1, AVIBE_DEF_MACRO, name, n);
                    added++;
                }
            }
        }
        else
            p++;
    }
}
