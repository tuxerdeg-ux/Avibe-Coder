/*
 * Regulaere Ausdruecke: Uebersetzung in ein kleines Programm und Ausfuehrung
 * mit einem Backtracking-Stapel auf dem Heap (keine Rekursion, daher kein
 * Stapelueberlauf bei langen Zeilen). Der Code benutzt nur malloc/free und
 * Standardfunktionen, damit er auch auf dem Entwicklungsrechner getestet
 * werden kann (tests/regex_test.c).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "avibe_regex.h"
#include "avibe_locale.h"
#include "avibe_msg.h"

#define MAX_INST      4096
#define MAX_CLASSES   96
#define MAX_REPEAT    200
#define MAX_STEPS     2000000L
#define MAX_STACK     262144UL

enum
{
    OP_CHAR, OP_ANY, OP_CLASS, OP_SPLIT, OP_JMP, OP_SAVE,
    OP_BOL, OP_EOL, OP_WORDB, OP_NWORDB, OP_MATCH
};

struct Inst
{
    UBYTE op;
    UBYTE c;      /* Zeichen, Klassennummer oder Speicherplatz */
    LONG x;       /* SPLIT: bevorzugtes Ziel, JMP: Ziel (relativ zu pc) */
    LONG y;       /* SPLIT: Ausweichziel (relativ zu pc) */
};

struct BtEntry
{
    LONG pc;      /* Verzweigung: pc; Wiederherstellung: -1 */
    LONG sp;      /* Verzweigung: sp; Wiederherstellung: alter Wert */
    LONG slot;    /* Wiederherstellung: Speicherplatz */
};

struct AvibeRegex
{
    struct Inst prog[MAX_INST];
    ULONG count;
    UBYTE classes[MAX_CLASSES][32];
    ULONG classCount;
    BOOL ignoreCase;
    ULONG groups;
    struct BtEntry *stack;
    ULONG stackSize;

    /* nur waehrend der Uebersetzung */
    const char *src;
    ULONG pos;
    const char *error;
};

/* ------------------------------------------------------------------------ */
/* Hilfen                                                                   */
/* ------------------------------------------------------------------------ */

static UBYTE Fold(UBYTE c)
{
    if (c >= 'A' && c <= 'Z')
        return (UBYTE)(c + 32);
    if (c >= 0xC0 && c <= 0xDE && c != 0xD7)
        return (UBYTE)(c + 32);
    return c;
}

static UBYTE Upper(UBYTE c)
{
    if (c >= 'a' && c <= 'z')
        return (UBYTE)(c - 32);
    if (c >= 0xE0 && c <= 0xFE && c != 0xF7)
        return (UBYTE)(c - 32);
    return c;
}

static BOOL IsWord(UBYTE c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
           (c >= 'A' && c <= 'Z') || c == '_' ||
           (c >= 0xC0 && c != 0xD7 && c != 0xF7);
}

static BOOL IsSpace(UBYTE c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' ||
           c == '\v';
}

static void SetBit(UBYTE *map, UBYTE c)
{
    map[c >> 3] |= (UBYTE)(1 << (c & 7));
}

static BOOL TestBit(const UBYTE *map, UBYTE c)
{
    return (map[c >> 3] & (1 << (c & 7))) != 0;
}

static void SetBitIc(struct AvibeRegex *re, UBYTE *map, UBYTE c)
{
    SetBit(map, c);
    if (re->ignoreCase)
    {
        SetBit(map, Fold(c));
        SetBit(map, Upper(c));
    }
}

/* ------------------------------------------------------------------------ */
/* Uebersetzer                                                              */
/* ------------------------------------------------------------------------ */

static void Fail(struct AvibeRegex *re, const char *message)
{
    if (re->error == NULL)
        re->error = message;
}

static LONG Emit(struct AvibeRegex *re, UBYTE op, UBYTE c, LONG x, LONG y)
{
    if (re->count >= MAX_INST)
    {
        Fail(re, MSG(MSG_EXPRESSION_TOO_LARGE));
        return (LONG)re->count - 1;
    }
    re->prog[re->count].op = op;
    re->prog[re->count].c = c;
    re->prog[re->count].x = x;
    re->prog[re->count].y = y;
    return (LONG)re->count++;
}

/* Befehl an Stelle at einfuegen (verschiebt den Rest). */
static void Insert(struct AvibeRegex *re, ULONG at, UBYTE op, LONG x, LONG y)
{
    if (re->count >= MAX_INST)
    {
        Fail(re, MSG(MSG_EXPRESSION_TOO_LARGE));
        return;
    }
    memmove(&re->prog[at + 1], &re->prog[at],
            (re->count - at) * sizeof(struct Inst));
    re->prog[at].op = op;
    re->prog[at].c = 0;
    re->prog[at].x = x;
    re->prog[at].y = y;
    re->count++;
}

static LONG NewClass(struct AvibeRegex *re)
{
    if (re->classCount >= MAX_CLASSES)
    {
        Fail(re, MSG(MSG_TOO_MANY_CHARACTER_CLASSES));
        return 0;
    }
    memset(re->classes[re->classCount], 0, 32);
    return (LONG)re->classCount++;
}

static int HexValue(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

/*
 * Einfaches Escape hinter '\': liefert das Zeichen (gueltig=TRUE) oder, fuer
 * \d \w \s usw., eine Klasse in map (klasse=TRUE, negiert in neg).
 */
static BOOL ParseEscape(struct AvibeRegex *re, UBYTE *ch, UBYTE *map,
                        BOOL *isClass)
{
    char c;
    UBYTE i;

    *isClass = FALSE;
    c = re->src[re->pos];
    if (c == '\0')
    {
        Fail(re, MSG(MSG_PATTERN_ENDS_WITH));
        return FALSE;
    }
    re->pos++;

    switch (c)
    {
        case 'n': *ch = '\n'; return TRUE;
        case 't': *ch = '\t'; return TRUE;
        case 'r': *ch = '\r'; return TRUE;
        case 'f': *ch = '\f'; return TRUE;
        case 'x':
        {
            int h = HexValue(re->src[re->pos]);
            int l = h >= 0 ? HexValue(re->src[re->pos + 1]) : -1;

            if (h < 0 || l < 0)
            {
                Fail(re, MSG(MSG_X_EXPECTS_TWO_HEX_DIGITS));
                return FALSE;
            }
            re->pos += 2;
            *ch = (UBYTE)(h * 16 + l);
            return TRUE;
        }
        case 'd': case 'D':
            for (i = '0'; i <= '9'; i++)
                SetBit(map, i);
            break;
        case 'w': case 'W':
        {
            unsigned v;

            for (v = 0; v < 256; v++)
                if (IsWord((UBYTE)v))
                    SetBit(map, (UBYTE)v);
            break;
        }
        case 's': case 'S':
        {
            unsigned v;

            for (v = 0; v < 256; v++)
                if (IsSpace((UBYTE)v))
                    SetBit(map, (UBYTE)v);
            break;
        }
        default:
            *ch = (UBYTE)c;
            return TRUE;
    }

    /* \D \W \S: Klasse umkehren (Zeilenumbruch bleibt ausgenommen). */
    if (c == 'D' || c == 'W' || c == 'S')
    {
        unsigned v;

        for (v = 0; v < 32; v++)
            map[v] = (UBYTE)~map[v];
    }
    *isClass = TRUE;
    return TRUE;
}

/* [ ... ] hinter dem '[' lesen. */
static void ParseClass(struct AvibeRegex *re)
{
    LONG index = NewClass(re);
    UBYTE *map = re->classes[index];
    BOOL negate = FALSE;
    BOOL first = TRUE;

    if (re->src[re->pos] == '^')
    {
        negate = TRUE;
        re->pos++;
    }

    for (;;)
    {
        UBYTE lo;
        BOOL isClass = FALSE;
        char c = re->src[re->pos];

        if (c == '\0')
        {
            Fail(re, MSG(MSG_MISSING));
            return;
        }
        if (c == ']' && !first)
        {
            re->pos++;
            break;
        }
        first = FALSE;
        re->pos++;

        if (c == '\\')
        {
            UBYTE tmp[32];
            unsigned v;

            memset(tmp, 0, sizeof(tmp));
            if (!ParseEscape(re, &lo, tmp, &isClass))
                return;
            if (isClass)
            {
                for (v = 0; v < 32; v++)
                    map[v] |= tmp[v];
                continue;
            }
        }
        else
            lo = (UBYTE)c;

        /* Bereich a-z? */
        if (re->src[re->pos] == '-' && re->src[re->pos + 1] != ']' &&
            re->src[re->pos + 1] != '\0')
        {
            UBYTE hi;
            unsigned v;

            re->pos++;
            c = re->src[re->pos++];
            if (c == '\\')
            {
                UBYTE tmp[32];

                memset(tmp, 0, sizeof(tmp));
                if (!ParseEscape(re, &hi, tmp, &isClass))
                    return;
                if (isClass)
                {
                    Fail(re, MSG(MSG_INVALID_RANGE));
                    return;
                }
            }
            else
                hi = (UBYTE)c;
            if (hi < lo)
            {
                Fail(re, MSG(MSG_INVALID_RANGE));
                return;
            }
            for (v = lo; v <= hi; v++)
                SetBitIc(re, map, (UBYTE)v);
        }
        else
            SetBitIc(re, map, lo);
    }

    if (negate)
    {
        unsigned v;

        for (v = 0; v < 32; v++)
            map[v] = (UBYTE)~map[v];
        map['\n' >> 3] &= (UBYTE)~(1 << ('\n' & 7));
    }
    Emit(re, OP_CLASS, (UBYTE)index, 0, 0);
}

static void ParseAlt(struct AvibeRegex *re, BOOL top);

/* Wiederholung auf das Stueck [start, count) anwenden. */
static void Repeat(struct AvibeRegex *re, ULONG start, LONG min, LONG max,
                   BOOL lazy)
{
    ULONG len = re->count - start;

    if (min == 0 && max == -1)            /* * */
    {
        Insert(re, start, OP_SPLIT, lazy ? (LONG)len + 2 : 1,
               lazy ? 1 : (LONG)len + 2);
        Emit(re, OP_JMP, 0, -(LONG)(len + 1), 0);
    }
    else if (min == 1 && max == -1)       /* + */
    {
        Emit(re, OP_SPLIT, 0, lazy ? 1 : -(LONG)len, lazy ? -(LONG)len : 1);
    }
    else if (min == 0 && max == 1)        /* ? */
    {
        Insert(re, start, OP_SPLIT, lazy ? (LONG)len + 1 : 1,
               lazy ? 1 : (LONG)len + 1);
    }
    else                                  /* {n,m} */
    {
        struct Inst *body;
        LONG i;

        if (len == 0)
            return;
        if (min > MAX_REPEAT || max > MAX_REPEAT)
        {
            Fail(re, MSG(MSG_REPEAT_COUNT_TOO_LARGE));
            return;
        }
        if ((ULONG)(max < 0 ? min + 1 : max) * len + re->count > MAX_INST)
        {
            Fail(re, MSG(MSG_EXPRESSION_TOO_LARGE));
            return;
        }
        body = (struct Inst *)malloc(len * sizeof(struct Inst));
        if (body == NULL)
        {
            Fail(re, MSG(MSG_NOT_ENOUGH_MEMORY_2));
            return;
        }
        memcpy(body, &re->prog[start], len * sizeof(struct Inst));
        re->count = start;

        for (i = 0; i < min; i++)
        {
            memcpy(&re->prog[re->count], body, len * sizeof(struct Inst));
            re->count += len;
        }
        if (max == -1)
        {
            ULONG at = re->count;

            memcpy(&re->prog[re->count], body, len * sizeof(struct Inst));
            re->count += len;
            Insert(re, at, OP_SPLIT, lazy ? (LONG)len + 2 : 1,
                   lazy ? 1 : (LONG)len + 2);
            Emit(re, OP_JMP, 0, -(LONG)(len + 1), 0);
        }
        else
        {
            for (i = min; i < max; i++)
            {
                ULONG at = re->count;

                memcpy(&re->prog[re->count], body, len * sizeof(struct Inst));
                re->count += len;
                Insert(re, at, OP_SPLIT, lazy ? (LONG)len + 1 : 1,
                       lazy ? 1 : (LONG)len + 1);
            }
        }
        free(body);
    }
}

/* {n}, {n,}, {n,m} lesen; FALSE, wenn es kein Zaehler ist (dann Literal). */
static BOOL ParseCount(struct AvibeRegex *re, LONG *min, LONG *max)
{
    ULONG p = re->pos + 1;
    LONG a = 0;
    LONG b;
    BOOL digits = FALSE;

    while (re->src[p] >= '0' && re->src[p] <= '9')
    {
        a = a * 10 + (re->src[p] - '0');
        if (a > 100000)
            a = 100000;
        digits = TRUE;
        p++;
    }
    if (!digits)
        return FALSE;
    b = a;
    if (re->src[p] == ',')
    {
        p++;
        if (re->src[p] == '}')
            b = -1;
        else
        {
            b = 0;
            digits = FALSE;
            while (re->src[p] >= '0' && re->src[p] <= '9')
            {
                b = b * 10 + (re->src[p] - '0');
                if (b > 100000)
                    b = 100000;
                digits = TRUE;
                p++;
            }
            if (!digits)
                return FALSE;
        }
    }
    if (re->src[p] != '}')
        return FALSE;
    if (b != -1 && b < a)
    {
        Fail(re, MSG(MSG_INVALID_COUNT_N_M));
        return FALSE;
    }
    re->pos = p + 1;
    *min = a;
    *max = b;
    return TRUE;
}

static void ParseSeq(struct AvibeRegex *re)
{
    for (;;)
    {
        char c = re->src[re->pos];
        ULONG start = re->count;
        BOOL atom = TRUE;

        if (c == '\0' || c == '|' || c == ')' || re->error != NULL)
            return;
        re->pos++;

        switch (c)
        {
            case '.':
                Emit(re, OP_ANY, 0, 0, 0);
                break;
            case '^':
                Emit(re, OP_BOL, 0, 0, 0);
                atom = FALSE;
                break;
            case '$':
                Emit(re, OP_EOL, 0, 0, 0);
                atom = FALSE;
                break;
            case '[':
                ParseClass(re);
                break;
            case '(':
            {
                BOOL capture = TRUE;
                ULONG group = 0;

                if (re->src[re->pos] == '?' && re->src[re->pos + 1] == ':')
                {
                    capture = FALSE;
                    re->pos += 2;
                }
                if (capture)
                {
                    if (re->groups >= AVIBE_REGEX_MAXGROUPS)
                    {
                        Fail(re, MSG(MSG_AT_MOST_9_GROUPS));
                        return;
                    }
                    group = ++re->groups;
                    Emit(re, OP_SAVE, (UBYTE)(2 * group), 0, 0);
                }
                ParseAlt(re, FALSE);
                if (re->src[re->pos] != ')')
                {
                    Fail(re, MSG(MSG_MISSING_2));
                    return;
                }
                re->pos++;
                if (capture)
                    Emit(re, OP_SAVE, (UBYTE)(2 * group + 1), 0, 0);
                break;
            }
            case '*': case '+': case '?':
                Fail(re, MSG(MSG_NOTHING_BEFORE_THE_REPEAT_OPERATOR));
                return;
            case '\\':
            {
                UBYTE ch = 0;
                BOOL isClass = FALSE;
                UBYTE map[32];

                if (re->src[re->pos] == 'b' || re->src[re->pos] == 'B')
                {
                    Emit(re, re->src[re->pos] == 'b' ? OP_WORDB : OP_NWORDB,
                         0, 0, 0);
                    re->pos++;
                    atom = FALSE;
                    break;
                }
                memset(map, 0, sizeof(map));
                if (!ParseEscape(re, &ch, map, &isClass))
                    return;
                if (isClass)
                {
                    LONG index = NewClass(re);

                    memcpy(re->classes[index], map, 32);
                    Emit(re, OP_CLASS, (UBYTE)index, 0, 0);
                }
                else
                    Emit(re, OP_CHAR, re->ignoreCase ? Fold(ch) : ch, 0, 0);
                break;
            }
            default:
                Emit(re, OP_CHAR, re->ignoreCase ? Fold((UBYTE)c) : (UBYTE)c,
                     0, 0);
                break;
        }

        /* Wiederholung */
        if (atom)
        {
            LONG min = -1;
            LONG max = -1;
            char q = re->src[re->pos];

            if (q == '*')
            {
                re->pos++;
                min = 0;
                max = -1;
            }
            else if (q == '+')
            {
                re->pos++;
                min = 1;
                max = -1;
            }
            else if (q == '?')
            {
                re->pos++;
                min = 0;
                max = 1;
            }
            else if (q == '{' && ParseCount(re, &min, &max))
                ;
            else
                min = -1;

            if (min >= 0)
            {
                BOOL lazy = FALSE;

                if (re->src[re->pos] == '?')
                {
                    lazy = TRUE;
                    re->pos++;
                }
                Repeat(re, start, min, max, lazy);
            }
        }
    }
}

static void ParseAlt(struct AvibeRegex *re, BOOL top)
{
    ULONG start = re->count;
    (void)top;

    ParseSeq(re);
    while (re->error == NULL && re->src[re->pos] == '|')
    {
        LONG jump;
        ULONG seqLen;

        re->pos++;
        /* SPLIT vor die bisherige Alternative setzen, dahinter ein JMP. */
        Insert(re, start, OP_SPLIT, 1, 0);
        jump = Emit(re, OP_JMP, 0, 0, 0);
        re->prog[start].y = (LONG)re->count - (LONG)start;  /* hinter JMP */
        ParseSeq(re);
        seqLen = re->count - (ULONG)jump;
        re->prog[jump].x = (LONG)seqLen;
    }
}

struct AvibeRegex *AvibeRegexCompile(const char *pattern, BOOL ignoreCase,
                                     char *error, ULONG errorSize)
{
    struct AvibeRegex *re;

    re = (struct AvibeRegex *)calloc(1, sizeof(*re));
    if (re == NULL)
    {
        if (error != NULL && errorSize > 0)
            snprintf(error, errorSize, "%s", MSG(MSG_NOT_ENOUGH_MEMORY_2));
        return NULL;
    }
    re->ignoreCase = ignoreCase;
    re->src = pattern;
    re->pos = 0;

    Emit(re, OP_SAVE, 0, 0, 0);      /* Platz 0/1: ganzer Treffer */
    ParseAlt(re, TRUE);
    if (re->error == NULL && re->src[re->pos] == ')')
        Fail(re, MSG(MSG_MISSING_3));
    Emit(re, OP_SAVE, 1, 0, 0);
    Emit(re, OP_MATCH, 0, 0, 0);

    if (re->error != NULL)
    {
        if (error != NULL && errorSize > 0)
            snprintf(error, errorSize, "%s", re->error);
        free(re);
        return NULL;
    }
    return re;
}

void AvibeRegexFree(struct AvibeRegex *re)
{
    if (re == NULL)
        return;
    free(re->stack);
    free(re);
}

/* ------------------------------------------------------------------------ */
/* Ausfuehrung                                                              */
/* ------------------------------------------------------------------------ */

static BOOL Push(struct AvibeRegex *re, ULONG *top, LONG pc, LONG sp, LONG slot)
{
    if (*top >= re->stackSize)
    {
        ULONG size = re->stackSize == 0 ? 1024 : re->stackSize * 2;
        struct BtEntry *grown;

        if (size > MAX_STACK)
        {
            if (re->stackSize >= MAX_STACK)
                return FALSE;
            size = MAX_STACK;
        }
        grown = (struct BtEntry *)realloc(re->stack, size * sizeof(*grown));
        if (grown == NULL)
            return FALSE;
        re->stack = grown;
        re->stackSize = size;
    }
    re->stack[*top].pc = pc;
    re->stack[*top].sp = sp;
    re->stack[*top].slot = slot;
    (*top)++;
    return TRUE;
}

/* Ein Versuch ab genau dieser Stelle. 1 Treffer, 0 keiner, -1 Abbruch. */
static int TryAt(struct AvibeRegex *re, const UBYTE *text, ULONG length,
                 ULONG start, LONG *caps)
{
    LONG pc = 0;
    LONG sp = (LONG)start;
    ULONG top = 0;
    LONG steps = 0;
    ULONG i;

    for (i = 0; i < AVIBE_REGEX_CAPS; i++)
        caps[i] = -1;

    for (;;)
    {
        const struct Inst *in = &re->prog[pc];
        BOOL ok = FALSE;

        if (++steps > MAX_STEPS)
            return -1;

        switch (in->op)
        {
            case OP_CHAR:
                if ((ULONG)sp < length)
                {
                    UBYTE c = text[sp];

                    if (re->ignoreCase)
                        c = Fold(c);
                    if (c == in->c)
                    {
                        sp++;
                        pc++;
                        ok = TRUE;
                    }
                }
                break;
            case OP_ANY:
                if ((ULONG)sp < length && text[sp] != '\n')
                {
                    sp++;
                    pc++;
                    ok = TRUE;
                }
                break;
            case OP_CLASS:
                if ((ULONG)sp < length && TestBit(re->classes[in->c], text[sp]))
                {
                    sp++;
                    pc++;
                    ok = TRUE;
                }
                break;
            case OP_SPLIT:
                if (!Push(re, &top, pc + in->y, sp, -1))
                    return -1;
                pc += in->x;
                ok = TRUE;
                break;
            case OP_JMP:
                pc += in->x;
                ok = TRUE;
                break;
            case OP_SAVE:
                if (!Push(re, &top, -1, caps[in->c], in->c))
                    return -1;
                caps[in->c] = sp;
                pc++;
                ok = TRUE;
                break;
            case OP_BOL:
                if (sp == 0 || text[sp - 1] == '\n')
                {
                    pc++;
                    ok = TRUE;
                }
                break;
            case OP_EOL:
                if ((ULONG)sp == length || text[sp] == '\n' ||
                    (text[sp] == '\r' &&
                     ((ULONG)sp + 1 == length || text[sp + 1] == '\n')))
                {
                    pc++;
                    ok = TRUE;
                }
                break;
            case OP_WORDB:
            case OP_NWORDB:
            {
                BOOL before = sp > 0 && IsWord(text[sp - 1]);
                BOOL after = (ULONG)sp < length && IsWord(text[sp]);
                BOOL boundary = before != after;

                if (boundary == (in->op == OP_WORDB))
                {
                    pc++;
                    ok = TRUE;
                }
                break;
            }
            case OP_MATCH:
                return 1;
        }

        if (ok)
            continue;

        /* Zurueck zur letzten Verzweigung, dabei Speicherplaetze zurueckstellen. */
        for (;;)
        {
            if (top == 0)
                return 0;
            top--;
            if (re->stack[top].pc < 0)
                caps[re->stack[top].slot] = re->stack[top].sp;
            else
            {
                pc = re->stack[top].pc;
                sp = re->stack[top].sp;
                break;
            }
        }
    }
}

int AvibeRegexSearch(struct AvibeRegex *re, const UBYTE *text, ULONG length,
                     ULONG start, LONG caps[AVIBE_REGEX_CAPS])
{
    ULONG pos;

    for (pos = start; pos <= length; pos++)
    {
        int result = TryAt(re, text, length, pos, caps);

        if (result != 0)
            return result;
    }
    return 0;
}
