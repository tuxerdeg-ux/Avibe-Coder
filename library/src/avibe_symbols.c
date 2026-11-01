/*
 * avibe.library - Symbolsuche (Funktionen, Strings, Symbole)
 * Copyright 2026 Christian Foltin
 *
 * Aufbauend auf dem Tokenizer: Der Text wird Zeile fuer Zeile zerlegt;
 * Kommentare und Zeichenketten sind damit schon erkannt. Die Funktion
 * liefert eine Liste in Reihenfolge des Auftretens (Beschreibung der
 * Schnittstelle: avibe_symbols.h).
 */

#include <exec/types.h>
#include "avibe_highlight.h"
#include "avibe_symbols.h"

#define MAX_LINE_TOKENS 128
#define MIN_STRING_LEN  3       /* mit Anfuehrungszeichen: "" wird ignoriert */

struct Scan
{
    ULONG lang;
    struct AvibeSymbol *out;
    ULONG max;
    ULONG stored;
    ULONG total;
    ULONG line;                 /* 1-basiert */
};

/* Zustand der C-Auswertung ueber Zeilen hinweg. */
struct CState
{
    LONG depth;                 /* Klammertiefe { } */
    LONG paren;                 /* Klammertiefe ( ) auf Ebene 0 */
    BOOL skipCont;              /* Fortsetzungszeile einer Direktive */
    BOOL typedefSeen;
    BOOL tagPending;            /* Name hinter struct/union/enum erwartet */
    BOOL haveTag;
    BOOL haveCand;
    BOOL prevExtern;
    BOOL externC;               /* extern "C" gesehen, { folgt */
    BOOL externOpen;            /* extern "C" { ist offen */
    BOOL haveLast;
    ULONG candLine, candCol, candLen;
    ULONG tagLine, tagCol, tagLen;
    ULONG lastLine, lastCol, lastLen;
    UBYTE cand[AVIBE_SYM_NAMELEN];
    UBYTE tag[AVIBE_SYM_NAMELEN];
    UBYTE last[AVIBE_SYM_NAMELEN];
};

static BOOL IsIdStart(UBYTE c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' ||
           c >= 0xC0;
}

static BOOL IsDigit(UBYTE c)
{
    return c >= '0' && c <= '9';
}

static BOOL IsIdChar(UBYTE c)
{
    return IsIdStart(c) || IsDigit(c);
}

static BOOL IsSpace(UBYTE c)
{
    return c == ' ' || c == '\t';
}

static UBYTE Lower(UBYTE c)
{
    return (c >= 'A' && c <= 'Z') ? (UBYTE)(c + 32) : c;
}

/* Wort (w, n) gleich Zeichenkette lit (ohne Beachtung der Gross-/Kleinschreibung)? */
static BOOL WordIs(const UBYTE *w, ULONG n, const char *lit)
{
    ULONG i;

    for (i = 0; i < n; i++)
    {
        if (lit[i] == 0 || Lower(w[i]) != (UBYTE)lit[i])
            return FALSE;
    }

    return lit[n] == 0;
}

static BOOL IsAllCaps(const UBYTE *w, ULONG n)
{
    ULONG i;
    BOOL letter = FALSE;

    for (i = 0; i < n; i++)
    {
        if (w[i] >= 'A' && w[i] <= 'Z')
            letter = TRUE;
        else if (!IsDigit(w[i]) && w[i] != '_')
            return FALSE;
    }

    return letter;
}

/* Eintrag anhaengen (zaehlt auch, was nicht mehr hineinpasst). */
static void Add(struct Scan *sc, ULONG kind, ULONG col, const UBYTE *name,
                ULONG n, ULONG line)
{
    sc->total++;

    if (sc->stored < sc->max && sc->out != NULL)
    {
        struct AvibeSymbol *o = &sc->out[sc->stored++];
        ULONG i, m = n;

        if (m > AVIBE_SYM_NAMELEN - 1)
            m = AVIBE_SYM_NAMELEN - 1;

        o->kind = kind;
        o->line = line;
        o->column = col;
        o->length = n;

        for (i = 0; i < m; i++)
            o->name[i] = (name[i] < 32) ? ' ' : (char)name[i];
        o->name[m] = 0;
    }
}

/* Zeichenkette (Token inklusive Anfuehrungszeichen) als Str-Eintrag. */
static void AddString(struct Scan *sc, const UBYTE *s, const struct AvibeToken *t)
{
    ULONG a = t->start, n = t->length;
    UBYTE q;

    if (sc->lang == AVIBE_LANG_PYTHON)
    {
        /* Praefix u/r/ur abziehen; Docstrings (dreifache Anfuehrungszeichen) nicht listen */
        while (n > 0 && (s[a] == 'u' || s[a] == 'U' || s[a] == 'r' || s[a] == 'R'))
        {
            a++;
            n--;
        }
        if (n >= 6 && s[a + 1] == s[a] && s[a + 2] == s[a])
            return;
    }
    q = s[a];

    if (n < MIN_STRING_LEN)
        return;
    if (q != '"' && !(q == '\'' && sc->lang != AVIBE_LANG_C &&
                      sc->lang != AVIBE_LANG_SHELL))
        return;

    /* Anfuehrungszeichen am Anfang und (falls vorhanden) am Ende abziehen. */
    a++;
    n--;
    if (n > 0 && s[a + n - 1] == q)
        n--;

    if (n > 0)
        Add(sc, AVIBE_SYM_STRING, a, s + a, n, sc->line);
}

/* Token, das die Stelle pos ueberdeckt (oder NULL). */
static const struct AvibeToken *TokAt(const struct AvibeToken *tk, ULONG nt,
                                      ULONG pos)
{
    ULONG i;

    for (i = 0; i < nt; i++)
    {
        if (tk[i].start <= pos && pos < tk[i].start + tk[i].length)
            return &tk[i];
    }

    return NULL;
}

static BOOL InCommentOrString(const struct AvibeToken *tk, ULONG nt, ULONG pos)
{
    const struct AvibeToken *t = TokAt(tk, nt, pos);

    return t != NULL && (t->type == AVIBE_TOK_COMMENT ||
                         t->type == AVIBE_TOK_STRING);
}

static ULONG SkipSpace(const UBYTE *s, ULONG len, ULONG i)
{
    while (i < len && IsSpace(s[i]))
        i++;
    return i;
}

static ULONG IdEnd(const UBYTE *s, ULONG len, ULONG i)
{
    while (i < len && IsIdChar(s[i]))
        i++;
    return i;
}

static void Copy(UBYTE *dst, const UBYTE *src, ULONG n)
{
    ULONG i;

    if (n > AVIBE_SYM_NAMELEN - 1)
        n = AVIBE_SYM_NAMELEN - 1;
    for (i = 0; i < n; i++)
        dst[i] = src[i];
    dst[n] = 0;
}

/* ------------------------------------------------------------------ */
/* C und C++                                                           */
/* ------------------------------------------------------------------ */

static void CResetStatement(struct CState *cs)
{
    cs->typedefSeen = FALSE;
    cs->tagPending = FALSE;
    cs->haveTag = FALSE;
    cs->haveCand = FALSE;
    cs->haveLast = FALSE;
    cs->paren = 0;
}

static void ScanC(struct Scan *sc, struct CState *cs, const UBYTE *s,
                  ULONG len, const struct AvibeToken *tk, ULONG nt)
{
    ULONG i = 0, ti = 0;
    BOOL first = TRUE;

    if (cs->skipCont)
    {
        cs->skipCont = (len > 0 && s[len - 1] == '\\');
        return;
    }

    while (i < len)
    {
        UBYTE c;

        while (ti < nt && tk[ti].start + tk[ti].length <= i)
            ti++;

        if (ti < nt && tk[ti].start <= i)
        {
            ULONG type = tk[ti].type, end = tk[ti].start + tk[ti].length;

            if (type == AVIBE_TOK_COMMENT)
            {
                i = end;
                continue;
            }

            if (type == AVIBE_TOK_STRING || type == AVIBE_TOK_NUMBER)
            {
                if (type == AVIBE_TOK_STRING && tk[ti].start == i)
                {
                    if (s[i] == '"' && cs->prevExtern && end - i >= 3 &&
                        s[i + 1] == 'C')
                        cs->externC = TRUE;
                    else
                        AddString(sc, s, &tk[ti]);
                }
                cs->prevExtern = FALSE;
                first = FALSE;
                i = end;
                continue;
            }
        }

        c = s[i];

        if (IsSpace(c))
        {
            i++;
            continue;
        }

        if (first && c == '#')
        {
            ULONG j = SkipSpace(s, len, i + 1), w = j;

            j = IdEnd(s, len, j);
            if (WordIs(s + w, j - w, "define"))
            {
                ULONG a = SkipSpace(s, len, j), e = IdEnd(s, len, a);

                if (e > a && IsIdStart(s[a]))
                    Add(sc, AVIBE_SYM_SYMBOL, a, s + a, e - a, sc->line);
            }
            cs->skipCont = (len > 0 && s[len - 1] == '\\');
            return;
        }

        first = FALSE;

        if (IsIdStart(c))
        {
            ULONG e = IdEnd(s, len, i), n = e - i;

            cs->prevExtern = WordIs(s + i, n, "extern");

            if (cs->depth == 0)
            {
                if (WordIs(s + i, n, "typedef"))
                    cs->typedefSeen = TRUE;
                else if (WordIs(s + i, n, "struct") ||
                         WordIs(s + i, n, "union") ||
                         WordIs(s + i, n, "enum") ||
                         WordIs(s + i, n, "class"))
                    cs->tagPending = TRUE;
                else if (cs->tagPending)
                {
                    cs->tagPending = FALSE;
                    cs->haveTag = TRUE;
                    Copy(cs->tag, s + i, n);
                    cs->tagLine = sc->line;
                    cs->tagCol = i;
                    cs->tagLen = n;
                }
                else if (cs->paren == 0)
                {
                    UBYTE nx = (UBYTE)(SkipSpace(s, len, e) < len
                                       ? s[SkipSpace(s, len, e)] : 0);

                    Copy(cs->last, s + i, n);
                    cs->lastLine = sc->line;
                    cs->lastCol = i;
                    cs->lastLen = n;
                    cs->haveLast = TRUE;

                    if (nx == '(' && !(n > 1 && s[i] == '_' && s[i + 1] == '_') &&
                        !WordIs(s + i, n, "sizeof") &&
                        !WordIs(s + i, n, "defined") &&
                        (!cs->haveCand || IsAllCaps(cs->cand, cs->candLen)))
                    {
                        ULONG nameAt = i, nameLen = n;

                        /* Makros wie DISPATCHER(Name) { ... }: das erste
                           Argument ist der Name der Funktion. */
                        if (IsAllCaps(s + i, n))
                        {
                            ULONG q = SkipSpace(s, len, e) + 1;
                            ULONG a = SkipSpace(s, len, q), ae = IdEnd(s, len, a);
                            ULONG z = SkipSpace(s, len, ae);

                            if (ae > a && IsIdStart(s[a]) && z < len &&
                                (s[z] == ')' || s[z] == ',') &&
                                !WordIs(s + a, ae - a, "void"))
                            {
                                nameAt = a;
                                nameLen = ae - a;
                            }
                        }

                        cs->haveCand = TRUE;
                        Copy(cs->cand, s + nameAt, nameLen);
                        cs->candLine = sc->line;
                        cs->candCol = nameAt;
                        cs->candLen = nameLen;
                    }
                }
            }

            i = e;
            continue;
        }

        cs->prevExtern = FALSE;

        if (c == '{')
        {
            if (cs->depth == 0 && cs->externC)
            {
                cs->externC = FALSE;
                cs->externOpen = TRUE;
            }
            else
            {
                if (cs->depth == 0)
                {
                    if (cs->haveCand && cs->paren == 0)
                        Add(sc, AVIBE_SYM_FUNCTION, cs->candCol, cs->cand,
                            cs->candLen, cs->candLine);
                    else if (cs->haveTag)
                        Add(sc, AVIBE_SYM_SYMBOL, cs->tagCol, cs->tag,
                            cs->tagLen, cs->tagLine);
                    cs->haveCand = FALSE;
                    cs->haveTag = FALSE;
                    cs->tagPending = FALSE;
                    cs->paren = 0;
                }
                cs->depth++;
            }
        }
        else if (c == '}')
        {
            if (cs->depth > 0)
            {
                cs->depth--;
                if (cs->depth == 0)
                {
                    cs->haveLast = FALSE;
                    cs->haveCand = FALSE;
                    cs->haveTag = FALSE;
                }
            }
            else if (cs->externOpen)
                cs->externOpen = FALSE;
        }
        else if (cs->depth == 0)
        {
            if (c == '(')
                cs->paren++;
            else if (c == ')')
            {
                if (cs->paren > 0)
                    cs->paren--;
            }
            else if (c == ';' && cs->paren == 0)
            {
                if (cs->typedefSeen && cs->haveLast)
                    Add(sc, AVIBE_SYM_SYMBOL, cs->lastCol, cs->last,
                        cs->lastLen, cs->lastLine);
                CResetStatement(cs);
            }
            else if (c == '=' && cs->paren == 0)
            {
                cs->haveCand = FALSE;
                cs->haveTag = FALSE;
                cs->tagPending = FALSE;
            }
        }

        i++;
    }
}

/* ------------------------------------------------------------------ */
/* Die uebrigen Sprachen: Zeilenanfang auswerten                       */
/* ------------------------------------------------------------------ */

/* Strings einer Zeile eintragen (fuer alle Sprachen ausser C). */
static void AddLineStrings(struct Scan *sc, const UBYTE *s,
                           const struct AvibeToken *tk, ULONG nt)
{
    ULONG i;

    for (i = 0; i < nt; i++)
    {
        if (tk[i].type == AVIBE_TOK_STRING)
            AddString(sc, s, &tk[i]);
    }
}

/* AmigaShell: lab/label, alias, set, setenv. */
static void ScanShell(struct Scan *sc, const UBYTE *s, ULONG len,
                      const struct AvibeToken *tk, ULONG nt)
{
    ULONG p = SkipSpace(s, len, 0), e, a, b;

    if (p >= len || s[p] == ';' || InCommentOrString(tk, nt, p))
        return;

    e = IdEnd(s, len, p);
    if (e == p)
        return;

    a = SkipSpace(s, len, e);
    b = IdEnd(s, len, a);

    if (WordIs(s + p, e - p, "lab") || WordIs(s + p, e - p, "label"))
    {
        if (b > a)
            Add(sc, AVIBE_SYM_FUNCTION, a, s + a, b - a, sc->line);
    }
    else if (WordIs(s + p, e - p, "alias") || WordIs(s + p, e - p, "set") ||
             WordIs(s + p, e - p, "setenv"))
    {
        /* Schalter wie "setenv SAVE name" ueberspringen */
        if (b > a && WordIs(s + a, b - a, "save"))
        {
            a = SkipSpace(s, len, b);
            b = IdEnd(s, len, a);
        }
        if (b > a)
            Add(sc, AVIBE_SYM_SYMBOL, a, s + a, b - a, sc->line);
    }
}

/* ARexx: "name:" am Zeilenanfang ist eine Sprungmarke bzw. Prozedur. */
static void ScanRexx(struct Scan *sc, const UBYTE *s, ULONG len,
                     const struct AvibeToken *tk, ULONG nt)
{
    ULONG p = SkipSpace(s, len, 0), e;

    if (p >= len || !IsIdStart(s[p]) || InCommentOrString(tk, nt, p))
        return;

    e = IdEnd(s, len, p);
    {
        ULONG k = SkipSpace(s, len, e);

        if (k < len && s[k] == ':' && !(k + 1 < len && s[k + 1] == ':'))
            Add(sc, AVIBE_SYM_FUNCTION, p, s + p, e - p, sc->line);
    }
}

/* Makefile: Ziele (Funktion) und Variablen (Symbol). */
static BOOL MakeTargetChar(UBYTE c)
{
    return IsIdChar(c) || c == '.' || c == '-' || c == '/' || c == '%' ||
           c == '$' || c == '(' || c == ')' || c == '+';
}

static void ScanMake(struct Scan *sc, const UBYTE *s, ULONG len,
                     const struct AvibeToken *tk, ULONG nt)
{
    ULONG e, k, p = 0;

    if (len == 0 || s[0] == '\t' || s[0] == '#' || IsSpace(s[0]) ||
        InCommentOrString(tk, nt, 0))
        return;

    /* Variablenzuweisung: NAME [:?+!]= wert */
    e = 0;
    while (e < len && (IsIdChar(s[e]) || s[e] == '.' || s[e] == '-'))
        e++;
    k = SkipSpace(s, len, e);

    if (e > 0 && k < len)
    {
        BOOL assign = FALSE;

        if (s[k] == '=')
            assign = TRUE;
        else if ((s[k] == ':' || s[k] == '?' || s[k] == '+' || s[k] == '!') &&
                 k + 1 < len && s[k + 1] == '=')
            assign = TRUE;
        else if (s[k] == ':' && k + 2 < len && s[k + 1] == ':' &&
                 s[k + 2] == '=')
            assign = TRUE;

        if (assign)
        {
            Add(sc, AVIBE_SYM_SYMBOL, 0, s, e, sc->line);
            return;
        }
    }

    /* Ziele: Woerter bis zum ersten ':' */
    for (k = 0; k < len && s[k] != ':'; k++)
    {
        if (!MakeTargetChar(s[k]) && !IsSpace(s[k]))
            return;
    }
    if (k >= len || (k + 1 < len && s[k + 1] == '='))
        return;

    while (p < k)
    {
        ULONG w;

        p = SkipSpace(s, k, p);
        w = p;
        while (p < k && !IsSpace(s[p]))
            p++;
        if (p > w)
        {
            /* Sondernamen wie .PHONY sind keine Ziele. */
            if (!(s[w] == '.' && w + 1 < p && s[w + 1] >= 'A' && s[w + 1] <= 'Z'))
                Add(sc, AVIBE_SYM_FUNCTION, w, s + w, p - w, sc->line);
        }
    }
}

/* Assembler: Marken (Funktion), equ/set/macro (Symbol). */
static BOOL AsmNameChar(UBYTE c)
{
    return IsIdChar(c) || c == '.' || c == '$';
}

static void ScanAsm(struct Scan *sc, const UBYTE *s, ULONG len,
                    const struct AvibeToken *tk, ULONG nt)
{
    ULONG p = SkipSpace(s, len, 0), e, a, b;

    if (p >= len || InCommentOrString(tk, nt, p))
        return;

    e = p;
    while (e < len && AsmNameChar(s[e]))
        e++;
    if (e == p)
        return;

    a = SkipSpace(s, len, e);
    b = a;
    while (b < len && AsmNameChar(s[b]))
        b++;

    /* gas: .macro name / .equ name, / .set name, */
    if (s[p] == '.')
    {
        if ((WordIs(s + p, e - p, ".macro") || WordIs(s + p, e - p, ".equ") ||
             WordIs(s + p, e - p, ".set") || WordIs(s + p, e - p, ".equiv")) &&
            b > a)
            Add(sc, AVIBE_SYM_SYMBOL, a, s + a, b - a, sc->line);
        return;
    }

    /* "macro name" */
    if (WordIs(s + p, e - p, "macro"))
    {
        if (b > a)
            Add(sc, AVIBE_SYM_SYMBOL, a, s + a, b - a, sc->line);
        return;
    }

    /* Nur ein Name ganz links (Spalte 0) kann eine Marke sein. */
    if (p != 0)
        return;

    if (a < len && (s[a] == '='))
    {
        Add(sc, AVIBE_SYM_SYMBOL, 0, s, e, sc->line);
        return;
    }
    if (b > a && (WordIs(s + a, b - a, "equ") || WordIs(s + a, b - a, "set") ||
                  WordIs(s + a, b - a, "macro") ||
                  WordIs(s + a, b - a, "equr") || WordIs(s + a, b - a, "reg")))
    {
        Add(sc, AVIBE_SYM_SYMBOL, 0, s, e, sc->line);
        return;
    }

    if (s[0] == ';' || s[0] == '*' || s[0] == '#' || s[0] == '@')
        return;

    Add(sc, AVIBE_SYM_FUNCTION, 0, s, e, sc->line);
}

/* Lua: function name(...), name = function, globale Zuweisungen. */
static BOOL LuaNameChar(UBYTE c)
{
    return IsIdChar(c) || c == '.' || c == ':';
}

static void ScanLua(struct Scan *sc, const UBYTE *s, ULONG len,
                    const struct AvibeToken *tk, ULONG nt)
{
    ULONG p = SkipSpace(s, len, 0), e, a, b;
    if (p >= len || !IsIdStart(s[p]) || InCommentOrString(tk, nt, p))
        return;

    e = IdEnd(s, len, p);

    if (WordIs(s + p, e - p, "local"))
    {
        p = SkipSpace(s, len, e);
        if (p >= len || !IsIdStart(s[p]))
            return;
        e = IdEnd(s, len, p);
    }

    if (WordIs(s + p, e - p, "function"))
    {
        a = SkipSpace(s, len, e);
        b = a;
        while (b < len && LuaNameChar(s[b]))
            b++;
        if (b > a)
            Add(sc, AVIBE_SYM_FUNCTION, a, s + a, b - a, sc->line);
        return;
    }

    /* name = function(...) bzw. name = wert */
    b = p;
    while (b < len && LuaNameChar(s[b]))
        b++;
    a = SkipSpace(s, len, b);

    if (a < len && s[a] == '=' && !(a + 1 < len && s[a + 1] == '='))
    {
        ULONG v = SkipSpace(s, len, a + 1);

        if (v + 8 <= len && WordIs(s + v, 8, "function"))
            Add(sc, AVIBE_SYM_FUNCTION, p, s + p, b - p, sc->line);
        else if (SkipSpace(s, len, 0) == 0)     /* nur am Zeilenanfang */
            Add(sc, AVIBE_SYM_SYMBOL, p, s + p, b - p, sc->line);
    }
}

/* Python: def name (auch Methoden), class Name, Zuweisungen in Spalte 0. */
static void ScanPython(struct Scan *sc, const UBYTE *s, ULONG len,
                       const struct AvibeToken *tk, ULONG nt)
{
    ULONG p = SkipSpace(s, len, 0), e, a, b;

    if (p >= len || !IsIdStart(s[p]) || InCommentOrString(tk, nt, p))
        return;

    e = IdEnd(s, len, p);

    if (e - p == 3 && s[p] == 'd' && s[p + 1] == 'e' && s[p + 2] == 'f')
    {
        a = SkipSpace(s, len, e);
        if (a < len && IsIdStart(s[a]))
            Add(sc, AVIBE_SYM_FUNCTION, a, s + a, IdEnd(s, len, a) - a, sc->line);
        return;
    }

    if (e - p == 5 && s[p] == 'c' && s[p + 1] == 'l' && s[p + 2] == 'a' &&
        s[p + 3] == 's' && s[p + 4] == 's')
    {
        a = SkipSpace(s, len, e);
        if (a < len && IsIdStart(s[a]))
            Add(sc, AVIBE_SYM_SYMBOL, a, s + a, IdEnd(s, len, a) - a, sc->line);
        return;
    }

    /* NAME = wert ganz links (Modulvariable oder Konstante) */
    if (p == 0)
    {
        b = SkipSpace(s, len, e);
        if (b < len && s[b] == '=' && !(b + 1 < len && s[b + 1] == '='))
            Add(sc, AVIBE_SYM_SYMBOL, 0, s, e, sc->line);
    }
}

/* ------------------------------------------------------------------ */
/* Einstieg                                                            */
/* ------------------------------------------------------------------ */

ULONG AvibeScanSymbols(ULONG lang, CONST_STRPTR text, ULONG length,
                       struct AvibeSymbol *out, ULONG max, ULONG *count)
{
    struct Scan sc;
    struct CState cs;
    struct AvibeToken tk[MAX_LINE_TOKENS];
    const UBYTE *t = (const UBYTE *)text;
    ULONG pos = 0, state = AVIBE_HL_STATE_START;
    ULONG i;
    UBYTE *z = (UBYTE *)&cs;

    for (i = 0; i < sizeof(cs); i++)
        z[i] = 0;

    sc.lang = lang;
    sc.out = out;
    sc.max = max;
    sc.stored = 0;
    sc.total = 0;
    sc.line = 0;

    if (t != NULL && lang != AVIBE_LANG_NONE && lang < AVIBE_LANG_COUNT)
    {
        while (pos < length)
        {
            const UBYTE *s = t + pos;
            ULONG len = 0, nt = 0;

            while (pos + len < length && s[len] != '\n')
                len++;
            pos += len + 1;
            if (len > 0 && s[len - 1] == '\r')
                len--;

            sc.line++;

            state = AvibeHighlightLine(lang, (CONST_STRPTR)s, len, state, tk,
                                       MAX_LINE_TOKENS, &nt);

            switch (lang)
            {
                case AVIBE_LANG_C:
                    ScanC(&sc, &cs, s, len, tk, nt);
                    break;
                case AVIBE_LANG_SHELL:
                    ScanShell(&sc, s, len, tk, nt);
                    AddLineStrings(&sc, s, tk, nt);
                    break;
                case AVIBE_LANG_REXX:
                    ScanRexx(&sc, s, len, tk, nt);
                    AddLineStrings(&sc, s, tk, nt);
                    break;
                case AVIBE_LANG_MAKE:
                    ScanMake(&sc, s, len, tk, nt);
                    AddLineStrings(&sc, s, tk, nt);
                    break;
                case AVIBE_LANG_ASM:
                    ScanAsm(&sc, s, len, tk, nt);
                    AddLineStrings(&sc, s, tk, nt);
                    break;
                case AVIBE_LANG_LUA:
                    ScanLua(&sc, s, len, tk, nt);
                    AddLineStrings(&sc, s, tk, nt);
                    break;
                case AVIBE_LANG_PYTHON:
                    ScanPython(&sc, s, len, tk, nt);
                    AddLineStrings(&sc, s, tk, nt);
                    break;
                default:
                    break;
            }
        }
    }

    if (count != NULL)
        *count = sc.stored;

    return sc.total;
}
