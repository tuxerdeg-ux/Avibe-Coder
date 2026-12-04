/*
 * avibe.library - Syntax-Highlighting: Tokenizer
 * Copyright 2026 Christian Foltin
 *
 * Reines C ohne Abhaengigkeit vom Amiga-SDK (ausser exec/types.h), damit
 * der Kern auch auf einem Linux-Rechner getestet werden kann
 * (library/test/Makefile). Schnittstelle: avibe_highlight.h.
 */

#include <exec/types.h>
#include "avibe_highlight.h"

/* ------------------------------------------------------------------ */
/* Zustand                                                             */
/* ------------------------------------------------------------------ */

/* Bits 0..7: Art, Bits 8..15: Zusatzwert (Tiefe, Ebene, Rezeptzeile). */
#define ST_NONE        0   /* normal */
#define ST_BLOCK       1   /* in Blockkommentar (arg: Tiefe bzw. Lua-Ebene) */
#define ST_LINECOMMENT 2   /* Zeilenkommentar mit Backslash am Ende */
#define ST_STRDQ       3   /* "..." ueber Zeilenende hinaus */
#define ST_STRSQ       4   /* '...' ueber Zeilenende hinaus */
#define ST_LONGSTR     5   /* Lua [[ ... ]] (arg: Ebene) */
#define ST_CONT        6   /* Fortsetzungszeile (arg 1: Make-Rezept) */
#define ST_TAG         7   /* HTML: innerhalb eines Tags ueber Zeilenende */

#define ST_MODE(s)     ((s) & 0xFFUL)
#define ST_ARG(s)      (((s) >> 8) & 0xFFUL)
#define ST_MAKE(m, a)  ((ULONG)(m) | ((ULONG)(a) << 8))

/* ------------------------------------------------------------------ */
/* Hilfen                                                              */
/* ------------------------------------------------------------------ */

struct HL
{
    const UBYTE *s;
    ULONG len;
    struct AvibeToken *tok;
    ULONG max;
    ULONG n;
};

static void Emit(struct HL *h, ULONG a, ULONG b, ULONG type)
{
    struct AvibeToken *t;

    if (type == AVIBE_TOK_NORMAL || b <= a || h->tok == NULL)
        return;

    if (h->n > 0)
    {
        t = &h->tok[h->n - 1];
        if (t->type == type && t->start + t->length == a)
        {
            t->length += b - a;
            return;
        }
    }

    if (h->n >= h->max)
        return;

    t = &h->tok[h->n++];
    t->start = a;
    t->length = b - a;
    t->type = type;
}

static BOOL IsIdStart(UBYTE c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' ||
           c >= 0x80;
}

static BOOL IsDigit(UBYTE c)
{
    return c >= '0' && c <= '9';
}

static BOOL IsIdChar(UBYTE c)
{
    return IsIdStart(c) || IsDigit(c);
}

static BOOL IsHex(UBYTE c)
{
    return IsDigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static BOOL IsSpace(UBYTE c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' ||
           c == '\v';
}

static UBYTE Lower(UBYTE c)
{
    return (c >= 'A' && c <= 'Z') ? (UBYTE)(c + 32) : c;
}

/* Naechstes Zeichen nach Leerraum ab i (0, wenn Zeilenende). */
static UBYTE NextNonSpace(const struct HL *h, ULONG i)
{
    while (i < h->len && (h->s[i] == ' ' || h->s[i] == '\t'))
        i++;
    return i < h->len ? h->s[i] : 0;
}

/*
 * Vergleich eines Wortes (w, n) mit einem Listeneintrag. Die Listen sind
 * aufsteigend nach strcmp sortiert und bei noCase kleingeschrieben.
 */
static int CmpWord(const UBYTE *w, ULONG n, const char *e, BOOL noCase)
{
    ULONG i;

    for (i = 0; i < n; i++)
    {
        UBYTE a = noCase ? Lower(w[i]) : w[i];
        UBYTE b = (UBYTE)e[i];

        if (b == 0)
            return 1;       /* Wort laenger als Eintrag */
        if (a != b)
            return a < b ? -1 : 1;
    }

    return e[n] == 0 ? 0 : -1;
}

static BOOL InList(const char *const *list, ULONG count, const UBYTE *w,
                   ULONG n, BOOL noCase)
{
    LONG lo = 0, hi = (LONG)count - 1;

    while (lo <= hi)
    {
        LONG mid = (lo + hi) / 2;
        int c = CmpWord(w, n, list[mid], noCase);

        if (c == 0)
            return TRUE;
        if (c < 0)
            hi = mid - 1;
        else
            lo = mid + 1;
    }

    return FALSE;
}

#define LISTSIZE(a) ((ULONG)(sizeof(a) / sizeof((a)[0])))
#define IN(list, w, n, nc) InList(list, LISTSIZE(list), w, n, nc)

/* Alles Grossbuchstaben/Ziffern/_ mit mindestens einem Buchstaben. */
static BOOL IsAllCaps(const UBYTE *w, ULONG n)
{
    ULONG i;
    BOOL letter = FALSE;

    if (n < 2 || IsDigit(w[0]))
        return FALSE;

    for (i = 0; i < n; i++)
    {
        if (w[i] >= 'A' && w[i] <= 'Z')
            letter = TRUE;
        else if (!IsDigit(w[i]) && w[i] != '_')
            return FALSE;
    }

    return letter;
}

/* Die Zeile ohne angehaengtes CR/LF. */
static ULONG TrimEol(const UBYTE *s, ULONG len)
{
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r'))
        len--;
    return len;
}

/*
 * String ab i (hinter dem Anfangszeichen oder in einer Fortsetzung) bis zum
 * schliessenden q. esc: Zeichen, das das naechste Zeichen schuetzt (0: keins).
 * dbl: verdoppeltes q ist ein Zeichen im String (ARexx, Pascal).
 * *cont wird TRUE, wenn die Zeile mit esc endet (Fortsetzung); sonst endet
 * ein nicht geschlossener String am Zeilenende. Rueckgabe: Index hinter dem
 * Ende.
 */
static ULONG ScanQuoted(const struct HL *h, ULONG i, UBYTE q, UBYTE esc,
                        BOOL dbl, BOOL *cont)
{
    const UBYTE *s = h->s;
    ULONG len = h->len;

    *cont = FALSE;

    while (i < len)
    {
        UBYTE c = s[i];

        if (esc != 0 && c == esc)
        {
            if (i + 1 >= len)
            {
                *cont = TRUE;
                return len;
            }
            i += 2;
            continue;
        }

        if (c == q)
        {
            if (dbl && i + 1 < len && s[i + 1] == q)
            {
                i += 2;
                continue;
            }
            return i + 1;
        }

        i++;
    }

    return len;
}

/* Sucht "*" "/" ab i; Rueckgabe Index hinter dem Ende oder len+1 (nicht gefunden). */
static ULONG FindStarSlash(const struct HL *h, ULONG i)
{
    while (i + 1 < h->len)
    {
        if (h->s[i] == '*' && h->s[i + 1] == '/')
            return i + 2;
        i++;
    }

    return h->len + 1;
}

/* Zahl (C-aehnlich): Ziffern, Buchstaben, '.', Exponent mit Vorzeichen. */
static ULONG ScanNumber(const struct HL *h, ULONG i, BOOL allowQuote)
{
    const UBYTE *s = h->s;
    ULONG len = h->len, j = i;
    BOOL hex = (s[j] == '0' && j + 1 < len && (s[j + 1] == 'x' || s[j + 1] == 'X'));

    while (j < len)
    {
        UBYTE ch = s[j];

        if (ch == '.')
        {
            if (j + 1 < len && s[j + 1] == '.')
                break;      /* ".." ist kein Teil der Zahl (Lua) */
            j++;
        }
        else if (IsIdChar(ch))
        {
            if (((!hex && (ch == 'e' || ch == 'E')) ||
                 (hex && (ch == 'p' || ch == 'P'))) &&
                j + 1 < len && (s[j + 1] == '+' || s[j + 1] == '-'))
                j++;
            j++;
        }
        else if (allowQuote && ch == '\'' && j + 1 < len && IsHex(s[j + 1]))
            j++;
        else
            break;
    }

    return j;
}

/* ------------------------------------------------------------------ */
/* C / C++                                                             */
/* ------------------------------------------------------------------ */

static const char *const cKeywords[] =
{
    "alignas", "alignof", "and", "asm", "auto", "break", "case", "catch",
    "class", "const", "const_cast", "constexpr", "continue", "decltype",
    "default", "delete", "do", "dynamic_cast", "else", "enum", "explicit",
    "export", "extern", "final", "for", "friend", "goto", "if", "inline",
    "mutable", "namespace", "new", "noexcept", "not", "operator", "or",
    "override", "private", "protected", "public", "register",
    "reinterpret_cast", "restrict", "return", "sizeof", "static",
    "static_assert", "static_cast", "struct", "switch", "template", "this",
    "thread_local", "throw", "try", "typedef", "typeid", "typename", "union",
    "using", "virtual", "volatile", "while"
};

static const char *const cTypes[] =
{
    "APTR", "BOOL", "BPTR", "BSTR", "BYTE", "CONST_APTR", "CONST_STRPTR",
    "Catalog", "Class", "ClassLibrary", "DOUBLE", "DateStamp", "Device",
    "ExAllData", "FILE", "FLOAT", "FileHandle", "FileInfoBlock", "Gadget",
    "Hook", "IORequest", "IPTR", "Image", "Interface", "IntuiMessage",
    "IntuiText", "LONG", "Library", "List", "Locale", "Menu", "MenuItem",
    "Message", "MinList", "MinNode", "MsgPort", "Node", "Object",
    "Process", "QUAD", "RastPort", "STRPTR", "Screen", "TEXT", "TagItem",
    "Task", "TextAttr", "TextFont", "UBYTE", "ULONG", "UQUAD", "UWORD",
    "ViewPort", "WORD", "Window", "_Bool", "bool", "char", "char16_t",
    "char32_t", "double", "float", "int", "int16", "int32", "int64",
    "int8", "long", "short", "signed", "uint16", "uint32", "uint64",
    "uint8", "unsigned", "void", "wchar_t"
};

static const char *const cConstants[] =
{
    "FALSE", "NULL", "TRUE", "false", "nullptr", "true"
};

/* MUI-Baumakros (Aufbau von Oberflaechen): wie Funktionen gefaerbt, auch ohne "(" */
static const char *const cMuiMacros[] =
{
    "ApplicationObject", "BodyChunkObject", "CheckMark", "Child",
    "ColGroup", "CycleObject", "End", "GaugeObject", "GroupObject",
    "HCenter", "HGroup", "HSpace", "HVSpace", "ImageObject", "ListObject",
    "ListviewObject", "MenuObject", "MenuObjectT", "MenuitemObject",
    "MenustripObject", "PopaslObject", "PopstringObject",
    "RectangleObject", "RegisterGroup", "ScrollgroupObject",
    "SimpleButton", "SliderObject", "StringObject", "TextObject",
    "VCenter", "VGroup", "VSpace", "VirtualGroup", "WindowObject"
};

/* Tag- und Flaggennamen wie MUIA_Window_Title, WA_Title, GA_ID: 2..8 Grossbuchstaben,
   Unterstrich, dann beliebiger Name. */
static BOOL IsAmigaTag(const UBYTE *w, ULONG n)
{
    ULONG i = 0;
    BOOL lower = FALSE;

    while (i < n && w[i] >= 'A' && w[i] <= 'Z')
        i++;
    if (i < 2 || i > 8 || i + 1 >= n || w[i] != '_')
        return FALSE;
    for (i++; i < n; i++)
        if (w[i] >= 'a' && w[i] <= 'z')
            lower = TRUE;

    return lower;
}

/* Schnittstellentypen wie ExecIFace, IntuitionIFace. */
static BOOL IsInterfaceType(const UBYTE *w, ULONG n)
{
    return n > 5 && w[n - 5] == 'I' && w[n - 4] == 'F' && w[n - 3] == 'a' &&
           w[n - 2] == 'c' && w[n - 1] == 'e';
}

static const char *const cPreproc[] =
{
    "define", "elif", "else", "endif", "error", "if", "ifdef", "ifndef",
    "import", "include", "include_next", "line", "pragma", "undef", "warning"
};

static ULONG LineC(struct HL *h, ULONG state)
{
    const UBYTE *s = h->s;
    ULONG len = h->len, i = 0, mode = ST_MODE(state);
    BOOL seen = FALSE;      /* schon ein Zeichen ausser Leerraum gesehen */
    BOOL tagNext = FALSE;   /* Name hinter struct/union/enum/class */

    if (mode == ST_BLOCK)
    {
        ULONG e = FindStarSlash(h, 0);

        if (e > len)
        {
            Emit(h, 0, len, AVIBE_TOK_COMMENT);
            return ST_MAKE(ST_BLOCK, 0);
        }
        Emit(h, 0, e, AVIBE_TOK_COMMENT);
        i = e;
        seen = TRUE;
    }
    else if (mode == ST_LINECOMMENT)
    {
        Emit(h, 0, len, AVIBE_TOK_COMMENT);
        return (len > 0 && s[len - 1] == '\\') ? ST_MAKE(ST_LINECOMMENT, 0) : 0;
    }
    else if (mode == ST_STRDQ || mode == ST_STRSQ)
    {
        BOOL cont;
        UBYTE q = (mode == ST_STRDQ) ? '"' : '\'';

        i = ScanQuoted(h, 0, q, '\\', FALSE, &cont);
        Emit(h, 0, i, AVIBE_TOK_STRING);
        if (cont)
            return ST_MAKE(mode, 0);
        seen = TRUE;
    }
    else if (mode == ST_CONT)
        seen = TRUE;        /* '#' ist hier kein Praeprozessor-Anfang */

    while (i < len)
    {
        UBYTE c = s[i];

        if (IsSpace(c))
        {
            i++;
            continue;
        }

        if (c == '/' && i + 1 < len && s[i + 1] == '*')
        {
            ULONG e = FindStarSlash(h, i + 2);

            if (e > len)
            {
                Emit(h, i, len, AVIBE_TOK_COMMENT);
                return ST_MAKE(ST_BLOCK, 0);
            }
            Emit(h, i, e, AVIBE_TOK_COMMENT);
            i = e;
            seen = TRUE;
            continue;
        }

        if (c == '/' && i + 1 < len && s[i + 1] == '/')
        {
            Emit(h, i, len, AVIBE_TOK_COMMENT);
            return (s[len - 1] == '\\') ? ST_MAKE(ST_LINECOMMENT, 0) : 0;
        }

        if (c == '#' && !seen)
        {
            ULONG j = i + 1, w;

            while (j < len && (s[j] == ' ' || s[j] == '\t'))
                j++;
            w = j;
            while (j < len && IsIdChar(s[j]))
                j++;

            if (j > w && IN(cPreproc, s + w, j - w, FALSE))
            {
                Emit(h, i, j, AVIBE_TOK_PREPROC);
                if ((j - w == 7 && CmpWord(s + w, 7, "include", FALSE) == 0) ||
                    (j - w == 6 && CmpWord(s + w, 6, "import", FALSE) == 0) ||
                    (j - w == 12 && CmpWord(s + w, 12, "include_next", FALSE) == 0))
                {
                    ULONG k = j;

                    while (k < len && (s[k] == ' ' || s[k] == '\t'))
                        k++;
                    if (k < len && s[k] == '<')
                    {
                        ULONG e = k + 1;

                        while (e < len && s[e] != '>')
                            e++;
                        if (e < len)
                        {
                            Emit(h, k, e + 1, AVIBE_TOK_STRING);
                            j = e + 1;
                        }
                    }
                }
            }
            else
                Emit(h, i, j, AVIBE_TOK_PREPROC);

            i = j;
            seen = TRUE;
            continue;
        }

        seen = TRUE;

        if (c == '"' || c == '\'')
        {
            BOOL cont;
            ULONG e = ScanQuoted(h, i + 1, c, '\\', FALSE, &cont);

            Emit(h, i, e, AVIBE_TOK_STRING);
            i = e;
            if (cont)
                return ST_MAKE(c == '"' ? ST_STRDQ : ST_STRSQ, 0);
            continue;
        }

        if (IsDigit(c) || (c == '.' && i + 1 < len && IsDigit(s[i + 1])))
        {
            ULONG e = ScanNumber(h, i, TRUE);

            Emit(h, i, e, AVIBE_TOK_NUMBER);
            i = e;
            continue;
        }

        if (IsIdStart(c))
        {
            ULONG e = i + 1, n;
            ULONG type = AVIBE_TOK_NORMAL;
            BOOL wasTag = tagNext;

            while (e < len && IsIdChar(s[e]))
                e++;
            n = e - i;
            tagNext = FALSE;

            if (wasTag)
                type = AVIBE_TOK_TYPE;
            else if (IN(cKeywords, s + i, n, FALSE))
            {
                type = AVIBE_TOK_KEYWORD;
                if ((n == 6 && CmpWord(s + i, 6, "struct", FALSE) == 0) ||
                    (n == 5 && CmpWord(s + i, 5, "union", FALSE) == 0) ||
                    (n == 5 && CmpWord(s + i, 5, "class", FALSE) == 0))
                    tagNext = TRUE;
            }
            else if (n == 4 && CmpWord(s + i, 4, "enum", FALSE) == 0)
            {
                type = AVIBE_TOK_KEYWORD;
                tagNext = TRUE;
            }
            else if (IN(cTypes, s + i, n, FALSE) ||
                     (n > 2 && s[e - 2] == '_' && s[e - 1] == 't'))
                type = AVIBE_TOK_TYPE;
            else if (IN(cConstants, s + i, n, FALSE))
                type = AVIBE_TOK_CONSTANT;
            else if (IsInterfaceType(s + i, n))
                type = AVIBE_TOK_TYPE;
            else if (IN(cMuiMacros, s + i, n, FALSE))
                type = AVIBE_TOK_FUNCTION;
            else if (IsAmigaTag(s + i, n) && NextNonSpace(h, e) != '(')
                type = AVIBE_TOK_CONSTANT;
            else if (IsAllCaps(s + i, n))
                type = (NextNonSpace(h, e) == '(') ? AVIBE_TOK_FUNCTION
                                                   : AVIBE_TOK_CONSTANT;
            else if (NextNonSpace(h, e) == '(')
                type = AVIBE_TOK_FUNCTION;

            Emit(h, i, e, type);
            i = e;
            continue;
        }

        i++;
    }

    return (len > 0 && s[len - 1] == '\\') ? ST_MAKE(ST_CONT, 0) : 0;
}

/* ------------------------------------------------------------------ */
/* AmigaShell                                                          */
/* ------------------------------------------------------------------ */

/* Ablauf- und Bedingungswoerter (ueberall in der Zeile). */
static const char *const shKeywords[] =
{
    "back", "else", "endif", "endskip", "eq", "error", "exists", "fail", "ge",
    "gt", "if", "lab", "label", "not", "skip", "val", "warn"
};

/*
 * Befehle der AmigaDOS-Referenz (wiki.amigaos.net, AmigaOS Manual: AmigaDOS
 * Command Reference) plus Systembefehle; nur an Befehlsstelle (erstes Wort einer
 * Zeile oder nach "run") als Funktion gefaerbt.
 */
static const char *const shCommands[] =
{
    "addaudiomodes", "addbuffers", "adddatatypes", "addnetinterface",
    "addnetroute", "alias", "applistinfo", "arp", "ask", "assign", "avail",
    "binddrivers", "break", "buildmaptable", "cachestat", "cd",
    "changetaskpri", "charsetconvert", "clip", "cmiboost", "conclip",
    "configurenetinterface", "copy", "countlines", "cpu", "cut", "date",
    "delete", "deletenetroute", "dir", "diskchange", "dismount",
    "dumpdebugbuffer", "echo", "ed", "edit", "endcli", "endshell", "eval",
    "execute", "failat", "fault", "fc-cache", "fc-cat", "fc-list", "fc-match",
    "fdtool", "filenote", "filesize", "flashtool", "foreach",
    "fs_plugin_cache", "fs_plugin_encrypt", "fs_set_flush_strategy", "ftp",
    "get", "getenv", "getnetstatus", "group", "help", "hi", "history",
    "iconx", "identd", "idetool", "info", "install", "ipf", "ipfstat",
    "ipmon", "ipnat", "iprefs", "join", "kdebug", "list", "loadmondrvs",
    "loadresource", "loadwb", "lock", "magtape", "makedir", "makelink",
    "md5sum", "memstat", "mkntfs", "mount", "mountinfo", "move",
    "netlogviewer", "netshutdown", "newcli", "newshell", "ntfscat", "ntfsck",
    "ntfscluster", "ntfsfix", "ntfsinfo", "ntfslabel", "ntfsls",
    "ntfsundelete", "ntfswipe", "nvgetvar", "nvsetvar", "openssl", "owner",
    "path", "pathpart", "petune", "ping", "pipe", "poolstat", "popcd",
    "prompt", "protect", "pushcd", "python", "quit", "reboot", "recorder",
    "relabel", "reloadapplist", "removenetinterface", "remrad", "rename",
    "requestchoice", "requestfile", "requeststring", "resident",
    "roadshowcontrol", "run", "rx", "rxc", "rxlib", "rxset", "samplenetspeed",
    "search", "set", "setclock", "setdate", "setdosdebug", "setenv",
    "setfont", "setfontcharset", "setkeyboard", "setpatch", "show68loads",
    "showapplist", "shownetstatus", "smartctl", "sort", "soundplayer",
    "stack", "status", "swapcd", "tcc", "tco", "tcpdump", "te", "tee",
    "traceroute", "ts", "type", "unalias", "unset", "unsetenv", "uptime",
    "urlopen", "usbctrl", "version", "wait", "waitforport", "wbinfo", "wbrun",
    "wbstartupctrl", "which", "why", "xad2lha", "xadlibinfo", "xadlist",
    "xadundisk", "xadunf", "xadunfile", "xadunfilem", "xaduntar", "xbench",
    "xdir", "xloadseg", "xpack", "xpk", "xquery", "xscan", "xtype", "xup"
};

static const char *const shDot[] =
{
    "bra", "def", "default", "dol", "dollar", "dot", "ket", "key", "popt"
};

static ULONG LineShell(struct HL *h)
{
    const UBYTE *s = h->s;
    ULONG len = h->len, i = 0;
    BOOL first = TRUE;      /* noch kein Wort in dieser Zeile */
    BOOL labelNext = FALSE;
    BOOL cmdPos = TRUE;     /* naechstes Wort steht an Befehlsstelle */

    while (i < len)
    {
        UBYTE c = s[i];

        if (IsSpace(c))
        {
            i++;
            continue;
        }

        if (c == ';')
        {
            Emit(h, i, len, AVIBE_TOK_COMMENT);
            return 0;
        }

        if (c == '"')
        {
            ULONG e = i + 1;

            while (e < len && s[e] != '"')
            {
                if (s[e] == '*' && e + 1 < len)
                    e++;
                e++;
            }
            if (e < len)
                e++;
            if (e > len)
                e = len;
            Emit(h, i, e, AVIBE_TOK_STRING);
            i = e;
            first = FALSE;
            cmdPos = FALSE;
            continue;
        }

        if (c == '.' && first)
        {
            ULONG e = i + 1;

            while (e < len && IsIdChar(s[e]))
                e++;
            if (e > i + 1 && IN(shDot, s + i + 1, e - i - 1, TRUE))
            {
                Emit(h, i, e, AVIBE_TOK_PREPROC);
                i = e;
                first = FALSE;
                continue;
            }
        }

        if (c == '$')
        {
            ULONG e = i + 1;

            if (e < len && s[e] == '$')
                e++;
            else
                while (e < len && IsIdChar(s[e]))
                    e++;
            if (e > i + 1)
            {
                Emit(h, i, e, AVIBE_TOK_VARIABLE);
                i = e;
                first = FALSE;
                continue;
            }
        }

        if (c == '<')
        {
            ULONG e = i + 1;

            if (e < len && IsIdStart(s[e]))
            {
                while (e < len && (IsIdChar(s[e]) || s[e] == '$'))
                    e++;
                if (e < len && s[e] == '>')
                {
                    Emit(h, i, e + 1, AVIBE_TOK_VARIABLE);
                    i = e + 1;
                    first = FALSE;
                    continue;
                }
            }
        }

        if (IsDigit(c))
        {
            ULONG e = i;

            while (e < len && IsIdChar(s[e]))
                e++;
            Emit(h, i, e, AVIBE_TOK_NUMBER);
            i = e;
            first = FALSE;
            cmdPos = FALSE;
            continue;
        }

        if (IsIdStart(c))
        {
            ULONG e = i + 1, n;
            BOOL atCommand = cmdPos;

            while (e < len && (IsIdChar(s[e]) || s[e] == '-'))
                e++;
            n = e - i;

            if (labelNext)
            {
                Emit(h, i, e, AVIBE_TOK_LABEL);
                labelNext = FALSE;
            }
            else if (IN(shKeywords, s + i, n, TRUE))
            {
                Emit(h, i, e, AVIBE_TOK_KEYWORD);
                if ((n == 3 && CmpWord(s + i, 3, "lab", TRUE) == 0) ||
                    (n == 5 && CmpWord(s + i, 5, "label", TRUE) == 0) ||
                    (n == 4 && CmpWord(s + i, 4, "skip", TRUE) == 0))
                    labelNext = TRUE;
            }
            else if (atCommand && IN(shCommands, s + i, n, TRUE))
                Emit(h, i, e, AVIBE_TOK_FUNCTION);

            /* Nach "run" folgt der eigentliche Befehl. */
            cmdPos = (n == 3 && CmpWord(s + i, 3, "run", TRUE) == 0);
            i = e;
            first = FALSE;
            continue;
        }

        first = FALSE;
        if (c == '>' || c == '<')
        {
            /* Umleitung ("run >nil: befehl"): Ziel ueberspringen, die
               Befehlsstelle bleibt erhalten. */
            i++;
            while (i < len && !IsSpace(s[i]))
                i++;
            continue;
        }
        if (c != '+')
            cmdPos = FALSE;
        i++;
    }

    return 0;
}

/* ------------------------------------------------------------------ */
/* ARexx                                                               */
/* ------------------------------------------------------------------ */

static const char *const rxKeywords[] =
{
    "address", "arg", "break", "by", "call", "do", "drop", "else", "end",
    "exit", "expose", "for", "forever", "if", "interpret", "iterate",
    "leave", "nop", "numeric", "options", "otherwise", "parse", "procedure",
    "pull", "push", "queue", "return", "say", "select", "signal", "then",
    "to", "trace", "until", "upper", "value", "var", "when", "while", "with"
};

static const char *const rxVariables[] =
{
    "rc", "result", "sigl"
};

static BOOL IsRexxSym(UBYTE c)
{
    return IsIdChar(c) || c == '.' || c == '!' || c == '?' || c == '$' ||
           c == '@' || c == '#';
}

static ULONG LineRexx(struct HL *h, ULONG state)
{
    const UBYTE *s = h->s;
    ULONG len = h->len, i = 0, depth = 0;
    BOOL first = TRUE;

    if (ST_MODE(state) == ST_BLOCK)
        depth = ST_ARG(state);

    for (;;)
    {
        /* Innerhalb eines Kommentars (auch verschachtelt). */
        if (depth > 0)
        {
            ULONG a = i;

            while (i < len && depth > 0)
            {
                if (s[i] == '/' && i + 1 < len && s[i + 1] == '*')
                {
                    depth++;
                    i += 2;
                }
                else if (s[i] == '*' && i + 1 < len && s[i + 1] == '/')
                {
                    depth--;
                    i += 2;
                }
                else
                    i++;
            }

            Emit(h, a, i, AVIBE_TOK_COMMENT);
            if (depth > 0)
                return ST_MAKE(ST_BLOCK, depth > 255 ? 255 : depth);
            first = FALSE;
        }

        if (i >= len)
            break;

        {
            UBYTE c = s[i];

            if (IsSpace(c))
            {
                i++;
                continue;
            }

            if (c == '/' && i + 1 < len && s[i + 1] == '*')
            {
                depth = 1;
                i += 2;
                Emit(h, i - 2, i, AVIBE_TOK_COMMENT);
                continue;
            }

            if (c == '"' || c == '\'')
            {
                BOOL cont;
                ULONG e = ScanQuoted(h, i + 1, c, 0, TRUE, &cont);

                if (e < len && (s[e] == 'x' || s[e] == 'X' || s[e] == 'b' ||
                                s[e] == 'B' || s[e] == 'c' || s[e] == 'C') &&
                    (e + 1 >= len || !IsRexxSym(s[e + 1])))
                    e++;
                Emit(h, i, e, AVIBE_TOK_STRING);
                i = e;
                first = FALSE;
                continue;
            }

            if (IsDigit(c) || (c == '.' && i + 1 < len && IsDigit(s[i + 1])))
            {
                ULONG e = i;

                while (e < len && (IsDigit(s[e]) || s[e] == '.'))
                    e++;
                if (e < len && (s[e] == 'e' || s[e] == 'E'))
                {
                    ULONG k = e + 1;

                    if (k < len && (s[k] == '+' || s[k] == '-'))
                        k++;
                    if (k < len && IsDigit(s[k]))
                    {
                        while (k < len && IsDigit(s[k]))
                            k++;
                        e = k;
                    }
                }
                Emit(h, i, e, AVIBE_TOK_NUMBER);
                i = e;
                first = FALSE;
                continue;
            }

            if (IsIdStart(c) || c == '!' || c == '?')
            {
                ULONG e = i + 1, n;
                BOOL dotted = FALSE;
                ULONG k;

                while (e < len && IsRexxSym(s[e]))
                {
                    if (s[e] == '.')
                        dotted = TRUE;
                    e++;
                }
                n = e - i;

                k = e;
                while (k < len && (s[k] == ' ' || s[k] == '\t'))
                    k++;

                if (first && k < len && s[k] == ':' &&
                    !(k + 1 < len && (s[k + 1] == ':' || s[k + 1] == '=')))
                    Emit(h, i, e, AVIBE_TOK_LABEL);
                else if (e < len && s[e] == '(')
                    Emit(h, i, e, AVIBE_TOK_FUNCTION);
                else if (!dotted && IN(rxKeywords, s + i, n, TRUE))
                    Emit(h, i, e, AVIBE_TOK_KEYWORD);
                else if (!dotted && IN(rxVariables, s + i, n, TRUE))
                    Emit(h, i, e, AVIBE_TOK_VARIABLE);

                i = e;
                first = FALSE;
                continue;
            }

            first = FALSE;
            i++;
        }
    }

    return 0;
}

/* ------------------------------------------------------------------ */
/* Makefile                                                            */
/* ------------------------------------------------------------------ */

static const char *const mkDirectives[] =
{
    "-include", "define", "else", "endef", "endif", "export", "ifdef",
    "ifeq", "ifndef", "ifneq", "include", "override", "private", "sinclude",
    "undefine", "unexport", "vpath"
};

static const char *const mkSpecial[] =
{
    ".DEFAULT", ".DELETE_ON_ERROR", ".INTERMEDIATE", ".NOTPARALLEL",
    ".ONESHELL", ".PHONY", ".PRECIOUS", ".SECONDARY", ".SECONDEXPANSION",
    ".SILENT", ".SUFFIXES"
};

static BOOL IsMakeNameChar(UBYTE c)
{
    return IsIdChar(c) || c == '.' || c == '-' || c == '/' || c == '%' ||
           c == '+';
}

/* $(NAME, ${NAME, $X ab i; Rueckgabe: Index hinter dem Eintrag. */
static ULONG MakeVarRef(struct HL *h, ULONG i)
{
    const UBYTE *s = h->s;
    ULONG len = h->len, e;

    if (i + 1 >= len)
        return i + 1;

    if (s[i + 1] == '(' || s[i + 1] == '{')
    {
        UBYTE close = (s[i + 1] == '(') ? ')' : '}';

        e = i + 2;
        while (e < len && IsMakeNameChar(s[e]))
            e++;
        if (e < len && s[e] == close)
            e++;
    }
    else
        e = i + 2;

    Emit(h, i, e, AVIBE_TOK_VARIABLE);
    return e;
}

static ULONG LineMake(struct HL *h, ULONG state)
{
    const UBYTE *s = h->s;
    ULONG len = h->len, i = 0, mode = ST_MODE(state);
    BOOL cont = (mode == ST_CONT);
    BOOL recipe;

    if (mode == ST_LINECOMMENT)
    {
        Emit(h, 0, len, AVIBE_TOK_COMMENT);
        return (len > 0 && s[len - 1] == '\\') ? ST_MAKE(ST_LINECOMMENT, 0) : 0;
    }

    recipe = (cont && ST_ARG(state) == 1) || (!cont && len > 0 && s[0] == '\t');

    if (!cont && !recipe)
    {
        ULONG w, e;

        while (i < len && (s[i] == ' ' || s[i] == '\t'))
            i++;

        if (i < len && s[i] == '#')
        {
            Emit(h, i, len, AVIBE_TOK_COMMENT);
            return (s[len - 1] == '\\') ? ST_MAKE(ST_LINECOMMENT, 0) : 0;
        }

        w = i;
        e = i;
        while (e < len && (IsMakeNameChar(s[e]) || (e == i && s[e] == '-')))
            e++;

        if (e > w && (IN(mkDirectives, s + w, e - w, FALSE) ||
                      IN(mkSpecial, s + w, e - w, FALSE)))
        {
            Emit(h, w, e, AVIBE_TOK_KEYWORD);
            i = e;
        }
        else if (e > w)
        {
            /* Zuweisung "NAME =", ":=", "::=", "?=", "+=", "!=". */
            ULONG k = e;

            while (k < len && (s[k] == ' ' || s[k] == '\t'))
                k++;
            if (k < len &&
                (s[k] == '=' ||
                 ((s[k] == ':' || s[k] == '?' || s[k] == '+' || s[k] == '!') &&
                  k + 1 < len && (s[k + 1] == '=' ||
                  (s[k] == ':' && s[k + 1] == ':' && k + 2 < len && s[k + 2] == '=')))))
            {
                Emit(h, w, e, AVIBE_TOK_VARIABLE);
                i = e;
            }
            else
            {
                /* Ziel: Text bis zum ersten ':' (nicht ":=") ausserhalb von $(). */
                ULONG p = w, depth = 0;

                while (p < len)
                {
                    if (s[p] == '$' && p + 1 < len && (s[p + 1] == '(' || s[p + 1] == '{'))
                    {
                        depth++;
                        p += 2;
                        continue;
                    }
                    if (depth > 0 && (s[p] == ')' || s[p] == '}'))
                    {
                        depth--;
                        p++;
                        continue;
                    }
                    if (depth == 0 && (s[p] == '#' || s[p] == '='))
                    {
                        p = len;
                        break;
                    }
                    if (depth == 0 && s[p] == ':' &&
                        !(p + 1 < len && s[p + 1] == '='))
                        break;
                    p++;
                }

                if (p < len && s[p] == ':')
                {
                    /* Ziele (ohne Variablenverweise) als Marke einfaerben. */
                    ULONG q = w;

                    while (q < p)
                    {
                        if (s[q] == '$' && q + 1 < p)
                            q = MakeVarRef(h, q);
                        else
                        {
                            ULONG r = q;

                            while (r < p && s[r] != '$' && !IsSpace(s[r]))
                                r++;
                            if (r == q)
                                r++;
                            Emit(h, q, r, AVIBE_TOK_LABEL);
                            q = r;
                        }
                    }
                    i = p;
                }
            }
        }
    }

    while (i < len)
    {
        UBYTE c = s[i];

        if (c == '$')
        {
            if (i + 1 < len && s[i + 1] == '$')
            {
                Emit(h, i, i + 2, AVIBE_TOK_VARIABLE);
                i += 2;
            }
            else
                i = MakeVarRef(h, i);
            continue;
        }

        if (c == '#' && (i == 0 || IsSpace(s[i - 1]) || !recipe))
        {
            Emit(h, i, len, AVIBE_TOK_COMMENT);
            return (s[len - 1] == '\\') ? ST_MAKE(ST_LINECOMMENT, 0) : 0;
        }

        if (recipe && (c == '"' || c == '\''))
        {
            BOOL cc;
            ULONG e = ScanQuoted(h, i + 1, c, c == '"' ? '\\' : 0, FALSE, &cc);

            Emit(h, i, e, AVIBE_TOK_STRING);
            i = e;
            continue;
        }

        if (c == '\\' && i + 1 >= len)
            return ST_MAKE(ST_CONT, recipe ? 1 : 0);

        i++;
    }

    return 0;
}

/* ------------------------------------------------------------------ */
/* Assembler (68k, PowerPC)                                            */
/* ------------------------------------------------------------------ */

static const char *const asDirectives[] =
{
    "align", "bss", "cnop", "code", "data", "dc", "dcb", "ds", "else", "end",
    "endc", "endif", "endm", "endr", "equ", "even", "fail", "if", "ifc",
    "ifd", "ifeq", "ifge", "ifgt", "ifle", "iflt", "ifnc", "ifnd", "ifne",
    "incbin", "include", "list", "macro", "nolist", "opt", "org", "public",
    "rept", "rs", "rsreset", "rsset", "section", "set", "text", "xdef",
    "xref"
};

static BOOL IsRegister(const UBYTE *w, ULONG n)
{
    static const char *const names[] =
    {
        "ccr", "ctr", "lr", "pc", "sp", "sr", "usp", "xer"
    };
    UBYTE a;

    if (n < 2)
        return FALSE;

    if (IN(names, w, n, TRUE))
        return TRUE;

    a = Lower(w[0]);

    if ((a == 'd' || a == 'a') && n == 2 && w[1] >= '0' && w[1] <= '7')
        return TRUE;

    if ((a == 'r' || a == 'f' || a == 'v') && n >= 2 && n <= 3)
    {
        ULONG v = 0, k;

        for (k = 1; k < n; k++)
        {
            if (!IsDigit(w[k]))
                break;
            v = v * 10 + (ULONG)(w[k] - '0');
        }
        if (k == n && v <= 31)
            return TRUE;
    }

    if (n == 3 && a == 'f' && Lower(w[1]) == 'p' && w[2] >= '0' && w[2] <= '7')
        return TRUE;

    if (n == 3 && a == 'c' && Lower(w[1]) == 'r' && w[2] >= '0' && w[2] <= '7')
        return TRUE;

    return FALSE;
}

static ULONG LineAsm(struct HL *h, ULONG state)
{
    const UBYTE *s = h->s;
    ULONG len = h->len, i = 0;
    BOOL expectOp = TRUE;

    if (ST_MODE(state) == ST_BLOCK)
    {
        ULONG e = FindStarSlash(h, 0);

        if (e > len)
        {
            Emit(h, 0, len, AVIBE_TOK_COMMENT);
            return ST_MAKE(ST_BLOCK, 0);
        }
        Emit(h, 0, e, AVIBE_TOK_COMMENT);
        i = e;
        expectOp = FALSE;
    }
    else if (len > 0)
    {
        ULONG c0 = s[0];

        if (c0 == '*' || c0 == ';')
        {
            Emit(h, 0, len, AVIBE_TOK_COMMENT);
            return 0;
        }

        if (c0 == '#')
        {
            /* "#include" usw. oder Kommentar. */
            ULONG j = 1, w;

            while (j < len && (s[j] == ' ' || s[j] == '\t'))
                j++;
            w = j;
            while (j < len && IsIdChar(s[j]))
                j++;
            if (j > w && IN(cPreproc, s + w, j - w, FALSE))
            {
                Emit(h, 0, j, AVIBE_TOK_PREPROC);
                i = j;
                expectOp = FALSE;
            }
            else
            {
                Emit(h, 0, len, AVIBE_TOK_COMMENT);
                return 0;
            }
        }
        else if (IsIdStart((UBYTE)c0) || c0 == '.' || IsDigit((UBYTE)c0) || c0 == '@')
        {
            /* Marke in Spalte 0 (mit oder ohne ':'). */
            ULONG e = 1;

            while (e < len && (IsIdChar(s[e]) || s[e] == '.' || s[e] == '$' ||
                               s[e] == '@'))
                e++;

            if (e < len && s[e] == ':')
            {
                Emit(h, 0, e + 1, AVIBE_TOK_LABEL);
                i = e + 1;
                if (i < len && s[i] == ':')
                    i++;
            }
            else if (c0 == '.' || e >= len || IsSpace(s[e]))
            {
                if (c0 != '.' && !IsDigit((UBYTE)c0))
                {
                    Emit(h, 0, e, AVIBE_TOK_LABEL);
                    i = e;
                }
                /* ".text" usw. in Spalte 0 ist eine Direktive: unten. */
            }
        }
    }

    while (i < len)
    {
        UBYTE c = s[i];

        if (IsSpace(c))
        {
            i++;
            continue;
        }

        if (c == ';' || (c == '/' && i + 1 < len && s[i + 1] == '/'))
        {
            Emit(h, i, len, AVIBE_TOK_COMMENT);
            return 0;
        }

        if (c == '/' && i + 1 < len && s[i + 1] == '*')
        {
            ULONG e = FindStarSlash(h, i + 2);

            if (e > len)
            {
                Emit(h, i, len, AVIBE_TOK_COMMENT);
                return ST_MAKE(ST_BLOCK, 0);
            }
            Emit(h, i, e, AVIBE_TOK_COMMENT);
            i = e;
            continue;
        }

        if (c == '"' || c == '\'')
        {
            BOOL cc;
            ULONG e = ScanQuoted(h, i + 1, c, '\\', FALSE, &cc);

            Emit(h, i, e, AVIBE_TOK_STRING);
            i = e;
            expectOp = FALSE;
            continue;
        }

        if (c == '$' && i + 1 < len && IsHex(s[i + 1]))
        {
            ULONG e = i + 1;

            while (e < len && IsHex(s[e]))
                e++;
            Emit(h, i, e, AVIBE_TOK_NUMBER);
            i = e;
            expectOp = FALSE;
            continue;
        }

        if (c == '%' && i + 1 < len && (s[i + 1] == '0' || s[i + 1] == '1'))
        {
            ULONG e = i + 1;

            while (e < len && (s[e] == '0' || s[e] == '1'))
                e++;
            Emit(h, i, e, AVIBE_TOK_NUMBER);
            i = e;
            expectOp = FALSE;
            continue;
        }

        if (IsDigit(c))
        {
            ULONG e = ScanNumber(h, i, FALSE);

            /* "1:" ist eine lokale Marke, "1b"/"1f" ein Verweis. */
            Emit(h, i, e, AVIBE_TOK_NUMBER);
            i = e;
            expectOp = FALSE;
            continue;
        }

        if (IsIdStart(c) || (c == '.' && i + 1 < len && IsIdStart(s[i + 1])))
        {
            ULONG e = i + 1, n, base;

            while (e < len && (IsIdChar(s[e]) || s[e] == '.' || s[e] == '$'))
                e++;
            n = e - i;

            if (expectOp)
            {
                /* Mnemonic oder Direktive (ohne Groessenendung ".l" usw.). */
                base = i;
                while (base < e && (base == i || s[base] != '.'))
                    base++;

                if (c == '.' || IN(asDirectives, s + i, base - i, TRUE))
                    Emit(h, i, e, AVIBE_TOK_KEYWORD);
                else
                    Emit(h, i, e, AVIBE_TOK_FUNCTION);
                expectOp = FALSE;
            }
            else if (IsRegister(s + i, n))
                Emit(h, i, e, AVIBE_TOK_TYPE);

            i = e;
            continue;
        }

        expectOp = FALSE;
        i++;
    }

    return 0;
}

/* ------------------------------------------------------------------ */
/* Lua                                                                 */
/* ------------------------------------------------------------------ */

static const char *const luaKeywords[] =
{
    "and", "break", "do", "else", "elseif", "end", "for", "function", "goto",
    "if", "in", "local", "not", "or", "repeat", "return", "then", "until",
    "while"
};

static const char *const luaConstants[] =
{
    "false", "nil", "true"
};

static const char *const luaLibs[] =
{
    "_ENV", "_G", "coroutine", "debug", "io", "math", "os", "package",
    "self", "string", "table", "utf8"
};

/*
 * Lange Klammer ab i ("[" "="* "["): Rueckgabe Ebene oder -1, *after = Index
 * hinter der oeffnenden Klammer.
 */
static LONG LuaOpenBracket(const struct HL *h, ULONG i, ULONG *after)
{
    ULONG j = i + 1, level = 0;

    if (i >= h->len || h->s[i] != '[')
        return -1;

    while (j < h->len && h->s[j] == '=')
    {
        level++;
        j++;
    }

    if (j < h->len && h->s[j] == '[')
    {
        *after = j + 1;
        return (LONG)level;
    }

    return -1;
}

/* Sucht "]" "="*level "]" ab i; Rueckgabe Index dahinter oder len+1. */
static ULONG LuaFindClose(const struct HL *h, ULONG i, ULONG level)
{
    const UBYTE *s = h->s;
    ULONG len = h->len;

    while (i < len)
    {
        if (s[i] == ']')
        {
            ULONG j = i + 1, l = 0;

            while (j < len && s[j] == '=')
            {
                l++;
                j++;
            }
            if (l == level && j < len && s[j] == ']')
                return j + 1;
        }
        i++;
    }

    return len + 1;
}

static ULONG LineLua(struct HL *h, ULONG state)
{
    const UBYTE *s = h->s;
    ULONG len = h->len, i = 0, mode = ST_MODE(state);
    BOOL afterFunc = FALSE;

    if (mode == ST_BLOCK || mode == ST_LONGSTR)
    {
        ULONG type = (mode == ST_BLOCK) ? AVIBE_TOK_COMMENT : AVIBE_TOK_STRING;
        ULONG e = LuaFindClose(h, 0, ST_ARG(state));

        if (e > len)
        {
            Emit(h, 0, len, type);
            return state;
        }
        Emit(h, 0, e, type);
        i = e;
    }
    else if (mode == ST_STRDQ || mode == ST_STRSQ)
    {
        BOOL cont;
        UBYTE q = (mode == ST_STRDQ) ? '"' : '\'';

        i = ScanQuoted(h, 0, q, '\\', FALSE, &cont);
        Emit(h, 0, i, AVIBE_TOK_STRING);
        if (cont)
            return ST_MAKE(mode, 0);
    }

    while (i < len)
    {
        UBYTE c = s[i];

        if (IsSpace(c))
        {
            i++;
            continue;
        }

        if (c == '-' && i + 1 < len && s[i + 1] == '-')
        {
            ULONG after;
            LONG level = LuaOpenBracket(h, i + 2, &after);

            if (level >= 0)
            {
                ULONG e = LuaFindClose(h, after, (ULONG)level);

                if (e > len)
                {
                    Emit(h, i, len, AVIBE_TOK_COMMENT);
                    return ST_MAKE(ST_BLOCK, level);
                }
                Emit(h, i, e, AVIBE_TOK_COMMENT);
                i = e;
                continue;
            }

            Emit(h, i, len, AVIBE_TOK_COMMENT);
            return 0;
        }

        if (c == '[')
        {
            ULONG after;
            LONG level = LuaOpenBracket(h, i, &after);

            if (level >= 0)
            {
                ULONG e = LuaFindClose(h, after, (ULONG)level);

                if (e > len)
                {
                    Emit(h, i, len, AVIBE_TOK_STRING);
                    return ST_MAKE(ST_LONGSTR, level);
                }
                Emit(h, i, e, AVIBE_TOK_STRING);
                i = e;
                continue;
            }
        }

        if (c == '"' || c == '\'')
        {
            BOOL cont;
            ULONG e = ScanQuoted(h, i + 1, c, '\\', FALSE, &cont);

            Emit(h, i, e, AVIBE_TOK_STRING);
            i = e;
            if (cont)
                return ST_MAKE(c == '"' ? ST_STRDQ : ST_STRSQ, 0);
            continue;
        }

        if (c == ':' && i + 1 < len && s[i + 1] == ':')
        {
            ULONG e = i + 2;

            while (e < len && IsIdChar(s[e]))
                e++;
            if (e > i + 2 && e + 1 < len + 0 && s[e] == ':' && e + 1 < len &&
                s[e + 1] == ':')
            {
                Emit(h, i, e + 2, AVIBE_TOK_LABEL);
                i = e + 2;
                continue;
            }
            i += 2;
            continue;
        }

        if (IsDigit(c) || (c == '.' && i + 1 < len && IsDigit(s[i + 1])))
        {
            ULONG e = ScanNumber(h, i, FALSE);

            Emit(h, i, e, AVIBE_TOK_NUMBER);
            i = e;
            continue;
        }

        if (IsIdStart(c))
        {
            ULONG e = i + 1, n;
            ULONG type = AVIBE_TOK_NORMAL;
            BOOL wasFunc = afterFunc;

            while (e < len && IsIdChar(s[e]))
                e++;
            n = e - i;
            afterFunc = FALSE;

            if (wasFunc)
            {
                type = AVIBE_TOK_FUNCTION;
                if (e < len && (s[e] == '.' || s[e] == ':'))
                    afterFunc = TRUE;
            }
            else if (IN(luaKeywords, s + i, n, FALSE))
            {
                type = AVIBE_TOK_KEYWORD;
                if (n == 8)
                    afterFunc = (CmpWord(s + i, 8, "function", FALSE) == 0);
            }
            else if (IN(luaConstants, s + i, n, FALSE))
                type = AVIBE_TOK_CONSTANT;
            else if (IN(luaLibs, s + i, n, FALSE))
                type = AVIBE_TOK_TYPE;
            else if (NextNonSpace(h, e) == '(' ||
                     (e < len && (s[e] == '"' || s[e] == '\'' || s[e] == '{')))
                type = AVIBE_TOK_FUNCTION;

            Emit(h, i, e, type);
            i = e;
            continue;
        }

        i++;
    }

    return 0;
}

/* ------------------------------------------------------------------ */
/* Hollywood (Skriptsprache von Airsoft Softwair, Handbuch 11.0)       */
/* ------------------------------------------------------------------ */

/* Hollywood unterscheidet nicht zwischen Gross- und Kleinschreibung:
   die Listen sind kleingeschrieben. */
static const char *const hwKeywords[] =
{
    "and", "block", "break", "case", "const", "continue", "default", "dim",
    "dimstr", "do", "else", "elseif", "endblock", "endfunction", "endif",
    "endswitch", "fallthrough", "for", "forever", "function", "global",
    "gosub", "goto", "if", "in", "label", "local", "next", "not", "or",
    "repeat", "return", "step", "switch", "then", "to", "until", "wend",
    "while", "xor"
};

static const char *const hwConstants[] =
{
    "false", "nil", "true"
};

/* Befehle aus den Bibliothekskapiteln des Handbuchs (Print, LoadBrush, ...). */
static const char *const hwFunctions[] =
{
    "abs", "acos", "activatedisplay", "add", "addarctopath", "addboxtopath",
    "addcircletopath", "addellipsetopath", "addfontpath", "addiconimage",
    "addmove", "addstr", "addtab", "addtexttopath", "allocconsolecolor",
    "allocmem", "allocmemfrompointer", "allocmemfromvirtualfile",
    "allowbackslash", "appendpath", "arc", "arcdistortbrush", "argb",
    "arraytostr", "asc", "asin", "assert", "asyncdrawframe", "atan",
    "atan2", "barreldistortbrush", "base64str", "beep", "beepconsole",
    "beginanimstream", "begindoublebuffer", "beginmusicstream",
    "beginrefresh", "bgpictobrush", "binstr", "bitclear", "bitcomplement",
    "bitset", "bittest", "bitxor", "blue", "blurbrush", "box",
    "breakeventhandler", "breakwhilemouseon", "brushtobgpic", "brushtogray",
    "brushtomonochrome", "brushtopenarray", "brushtorgbarray", "byteasc",
    "bytechr", "bytelen", "byteoffset", "bytestrstr", "byteval",
    "calljavamethod", "cancelasyncdraw", "cancelasyncoperation",
    "canonizepath", "cast", "ceil", "changeapplicationicon",
    "changebrushtransparency", "changedirectory", "changedisplaymode",
    "changedisplaysize", "changeinterval", "charcoalbrush", "charoffset",
    "charwidth", "checkevent", "checkevents", "chr", "circle",
    "clearclipboard", "clearconsole", "clearconsolestyle", "clearevents",
    "clearinterval", "clearmove", "clearobjectdata", "clearpath",
    "clearscreen", "clearserialqueue", "cleartimeout", "closeamigaguide",
    "closeanim", "closeaudio", "closecatalog", "closeconnection",
    "closeconsole", "closedirectory", "closedisplay", "closefile",
    "closefont", "closemusic", "closepath", "closeregistrykey",
    "closeresourcemonitor", "closeserialport", "closeserver",
    "closeudpobject", "closevideo", "cls", "collectgarbage", "collision",
    "colorrequest", "comparedates", "comparestr", "compressfile", "concat",
    "configurejoystick", "consoleprint", "consoleprintnr", "consoleprompt",
    "continueasyncoperation", "contrastbrush", "contrastpalette",
    "convertstr", "converttobrush", "copyanim", "copybgpic", "copybrush",
    "copyconsolewindow", "copyfile", "copylayer", "copymem",
    "copyobjectdata", "copypalette", "copypath", "copypens", "copysample",
    "copysprite", "copytable", "copytextobject", "cos",
    "countdirectoryentries", "countjoysticks", "countstr", "crc32",
    "crc32str", "createanim", "createbgpic", "createborderbrush",
    "createbrush", "createbutton", "createclipregion",
    "createconsolewindow", "createdirectory", "createdisplay", "createfile",
    "createfont", "creategradientbgpic", "creategradientbrush",
    "createicon", "createkeydown", "createlayer", "createlist",
    "createmenu", "createmusic", "createpalette", "createpointer",
    "createport", "createregistrykey", "createrexxport", "createsample",
    "createserver", "createshadowbrush", "createshortcut", "createsprite",
    "createtextobject", "createtexturedbgpic", "createtexturedbrush",
    "createudpobject", "cropbrush", "ctrlcquit", "curveto", "cyclepalette",
    "datetotimestamp", "datetoutc", "debugoutput", "debugprint",
    "debugprintnr", "debugprompt", "decomposeconsolechr", "decompressfile",
    "decreasepointer", "definevirtualfile", "definevirtualfilefromstring",
    "deg", "deletealphachannel", "deletebutton", "deleteconsolechr",
    "deleteconsoleline", "deletefile", "deletemask", "deleteprefs",
    "deselectmenuitem", "deserializetable", "directoryitems",
    "disableadvancedconsole", "disablebutton", "disableevent",
    "disableeventhandler", "disablelayers", "disablelinehook",
    "disablemenuitem", "disableplugin", "disableprecalculation",
    "disablevwait", "displayanimframe", "displaybgpic", "displaybgpicpart",
    "displaybgpicpartfx", "displaybrush", "displaybrushfx",
    "displaybrushpart", "displaysprite", "displaytextobject",
    "displaytextobjectfx", "displaytransitionfx", "displayvideoframe",
    "div", "domove", "downloadfile", "drawconsoleborder", "drawconsolebox",
    "drawconsolehline", "drawconsolevline", "drawpath", "dumplayers",
    "dumpmem", "edgebrush", "ellipse", "embossbrush", "emptystr",
    "enableadvancedconsole", "enablebutton", "enableevent",
    "enableeventhandler", "enablelayers", "enablelinehook",
    "enablemenuitem", "enableplugin", "enableprecalculation", "enablevwait",
    "end", "enddoublebuffer", "endianswap", "endrefresh", "endselect",
    "endswith", "eof", "eraseconsole", "error", "escapequit", "eval",
    "execute", "exists", "exitonerror", "exp", "extendbrush",
    "extractpalette", "fehlercodes", "fileattributes", "filelength",
    "filelines", "filepart", "filepos", "filerequest", "filesize",
    "filetostring", "fillmem", "fillmusicbuffer", "findstr",
    "finishanimstream", "finishasyncdraw", "finishmusicstream",
    "flashconsole", "flip", "flipbrush", "flipsprite", "floodfill", "floor",
    "flushfile", "flushmusicbuffer", "flushserialport", "fontrequest",
    "forcepathuse", "forcesound", "forcevideodriver", "foreach", "foreachi",
    "formatconsoleline", "formatdate", "formatnumber", "formatstr", "frac",
    "freeanim", "freebgpic", "freebrush", "freeclipregion",
    "freeconsolecolor", "freeconsolewindow", "freedisplay",
    "freeeventcache", "freeglyphcache", "freeicon", "freelayers", "freemem",
    "freemenu", "freemodule", "freepalette", "freepath", "freepointer",
    "freesample", "freesprite", "freetextobject", "frexp", "fullpath",
    "gammabrush", "gammapalette", "gcinfo", "getallocconsolecolor",
    "getanimframe", "getapplicationinfo", "getapplicationlist", "getasset",
    "getassignpaths", "getattribute", "getavailablefonts", "getbaudrate",
    "getbestpen", "getbrushlink", "getbrushpen", "getbulletcolor",
    "getcatalogstring", "getchannels", "getcharmaps", "getclipboard",
    "getcommandline", "getconnectionip", "getconnectionport",
    "getconnectionprotocol", "getconsolebackground", "getconsolechr",
    "getconsolecolor", "getconsolecontrolchr", "getconsolecursor",
    "getconsoleorigin", "getconsolesize", "getconsolestr",
    "getconsolestyle", "getconsolewindow", "getconstant", "getcountryinfo",
    "getcurrentdirectory", "getcurrentpoint", "getdash", "getdatabits",
    "getdate", "getdatenum", "getdefaultadapter", "getdefaultencoding",
    "getdefaultloader", "getdirectoryentry", "getdisplaymodes", "getdtr",
    "getenv", "geterrorname", "geteventcode", "getfileargument",
    "getfileattributes", "getfillrule", "getfillstyle", "getflowcontrol",
    "getfontcolor", "getfontstyle", "getformstyle", "getfpslimit",
    "getfreepen", "getfrontscreen", "gethostname", "geticonproperties",
    "getitem", "getkerningpair", "getkey", "getlanguageinfo",
    "getlasterror", "getlayeratpos", "getlayergroupmembers",
    "getlayergroups", "getlayerpen", "getlayerstyle", "getlinecap",
    "getlinejoin", "getlinewidth", "getlocaleinfo", "getlocalinterfaces",
    "getlocalip", "getlocalport", "getlocalprotocol", "getmacaddress",
    "getmemoryinfo", "getmempointer", "getmemstring", "getmetatable",
    "getmiterlimit", "getmonitors", "getmusicsample", "getobjectdata",
    "getobjects", "getobjecttype", "getpalettepen", "getparity",
    "getpathextents", "getpatternposition", "getpen", "getplugins",
    "getprogramdirectory", "getprograminfo", "getpubscreens",
    "getrandomcolor", "getrandomfx", "getrawarguments", "getrealcolor",
    "getrts", "getsampledata", "getserializemode", "getshortcutpath",
    "getsongposition", "getstartdirectory", "getstopbits",
    "getsystemcountry", "getsysteminfo", "getsystemlanguage",
    "gettempfilename", "gettime", "gettimer", "gettimestamp", "gettimezone",
    "gettype", "getversion", "getvideoframe", "getvolumeinfo",
    "getvolumename", "getweekday", "grabdesktop", "green", "grouplayer",
    "hasitem", "haveconsole", "havefreechannel", "haveitem", "haveobject",
    "haveobjectdata", "haveplugin", "haverexxport", "havevolume", "hexstr",
    "hideconsolecursor", "hidedisplay", "hidekeyboard", "hidelayer",
    "hidelayerfx", "hidepointer", "hidescreen", "hypot", "ignorecase",
    "iif", "imagerequest", "increasepointer", "initconsolecolor",
    "inkeystr", "insertconsolechr", "insertconsoleline", "insertconsolestr",
    "insertitem", "insertlayer", "insertsample", "insertstr",
    "installeventhandler", "int", "intersection", "invertalphachannel",
    "invertbrush", "invertmask", "invertpalette", "ipairs",
    "isabsolutepath", "isalnum", "isalpha", "isanim", "isanimplaying",
    "isbrushempty", "ischannelplaying", "iscntrl", "isdigit", "isdirectory",
    "isfinite", "isgraph", "isinf", "iskeydown", "isleftmouse", "islower",
    "ismenuitemdisabled", "ismenuitemselected", "ismidmouse", "ismodule",
    "ismusic", "ismusicplaying", "isnan", "isnil", "isonline",
    "ispathempty", "ispicture", "isprint", "ispunct", "isrightmouse",
    "issample", "issampleplaying", "issound", "isspace", "istableempty",
    "isunicode", "isupper", "isvideo", "isvideoplaying", "isxdigit",
    "joyaxisx", "joyaxisy", "joyaxisz", "joybutton", "joydir", "joyhat",
    "layerexists", "layergroupexists", "layertoback", "layertofront", "ld",
    "ldexp", "leftmousequit", "leftstr", "legacycontrol", "limit", "line",
    "lineto", "listitems", "listrequest", "ln", "loadanim", "loadanimframe",
    "loadbgpic", "loadbrush", "loadicon", "loadmodule", "loadpalette",
    "loadplugin", "loadprefs", "loadsample", "loadsprite", "locate", "log",
    "lowerstr", "makebutton", "makeconsolechr", "makedate", "makedirectory",
    "makehostpath", "matchpattern", "matrix2d", "max", "md5", "md5str",
    "memtotable", "mergelayers", "midstr", "min", "mixbrush", "mixrgb",
    "mixsample", "mod", "modifyanimframes", "modifybutton", "modifykeydown",
    "modifylayerframes", "modulatebrush", "modulatepalette",
    "monitordirectory", "mousex", "mousey", "moveanim", "movebrush",
    "moveconsolewindow", "movedisplay", "movefile", "movelayer",
    "movepointer", "movesprite", "movetextobject", "moveto", "mul",
    "nearlyequal", "nextdirectoryentry", "nextframe", "nextitem",
    "nextregistrykeyentry", "normalizepath", "nprint", "oilpaintbrush",
    "openamigaguide", "openanim", "openaudio", "opencatalog",
    "openconnection", "openconsole", "opendirectory", "opendisplay",
    "openfile", "openfont", "openmusic", "openregistrykey",
    "openresourcemonitor", "openserialport", "openurl", "openvideo", "pack",
    "padnum", "pairs", "palettetogray", "parsedate", "pathitems",
    "pathpart", "pathrequest", "pathtobrush", "patternfindstr",
    "patternfindstrdirect", "patternfindstrshort", "patternreplacestr",
    "pauselayer", "pausemodule", "pausemusic", "pausetimer", "pausevideo",
    "peek", "peekclipboard", "penarraytobrush", "performselector",
    "permissionrequest", "perspectivedistortbrush", "pi", "pixelatebrush",
    "playanim", "playanimdisk", "playlayer", "playmodule", "playmusic",
    "playsample", "playsubsong", "playvideo", "plot", "poke",
    "polardistortbrush", "pollserialqueue", "polygon", "popupmenu", "pow",
    "print", "quantizebrush", "rad", "raiseonerror", "rasterizebrush",
    "rawdiv", "rawequal", "rawget", "rawset", "readbrushpixel", "readbyte",
    "readbytes", "readchr", "readconsolekey", "readconsolestr",
    "readdirectory", "readfloat", "readfunction", "readint", "readline",
    "readmem", "readpen", "readpixel", "readregistrykey", "readserialdata",
    "readshort", "readstring", "readtable", "receivedata", "receiveudpdata",
    "recordaudio", "red", "reducealphachannel", "refreshconsole",
    "refreshdisplay", "refreshlayer", "relcurveto", "rellineto",
    "relmoveto", "remapbrush", "removebrushpalette", "removebutton",
    "removeiconimage", "removeitem", "removekeydown", "removelayer",
    "removelayerfx", "removelayers", "removesprite", "removesprites",
    "rename", "renderlayer", "repeatstr", "replacecolors", "replacestr",
    "resetkeystates", "resettabs", "resettimer", "resolvehostname",
    "resumelayer", "resumemodule", "resumemusic", "resumetimer",
    "resumevideo", "reversefindstr", "reversestr", "rewinddirectory", "rgb",
    "rgbarraytobrush", "richtungskonstanten", "rightstr", "rnd", "rndf",
    "rndseed", "rndstrong", "rol", "ror", "rotatebrush", "rotatelayer",
    "rotatetextobject", "round", "rt", "run", "runcallback",
    "runrexxscript", "sar", "saveanim", "savebrush", "saveicon",
    "savemusic", "savepalette", "saveprefs", "savesample", "savesnapshot",
    "scaleanim", "scalebgpic", "scalebrush", "scalelayer", "scalesprite",
    "scaletextobject", "schriftdeklaration", "scrollconsole", "seek",
    "seeklayer", "seekmusic", "seekvideo", "selectalphachannel",
    "selectanim", "selectbgpic", "selectbrush", "selectconsolewindow",
    "selectdisplay", "selectlayer", "selectmask", "selectmenuitem",
    "selectpalette", "sendapplicationmessage", "senddata", "sendmessage",
    "sendrexxcommand", "sendudpdata", "sepiatonebrush", "serializetable",
    "setallocconsolecolor", "setalphaintensity", "setanimframedelay",
    "setbaudrate", "setborderpen", "setbrushdepth", "setbrushpalette",
    "setbrushpen", "setbrushtransparency", "setbrushtransparentpen",
    "setbulletcolor", "setbulletpen", "setchannelvolume", "setclipboard",
    "setclipregion", "setconsolebackground", "setconsolecolor",
    "setconsolecursor", "setconsoleoptions", "setconsolestyle",
    "setconsoletitle", "setcxkey", "setcycletable", "setdash",
    "setdatabits", "setdefaultadapter", "setdefaultencoding",
    "setdefaultloader", "setdepth", "setdisplayattributes", "setdithermode",
    "setdrawpen", "setdrawtagsdefault", "setdtr", "setenv",
    "seteventtimeout", "setfileattributes", "setfileencoding",
    "setfillrule", "setfillstyle", "setflowcontrol", "setfont",
    "setfontcolor", "setfontstyle", "setformstyle", "setfpslimit",
    "setgradientpalette", "seticonproperties", "setinterval", "setiomode",
    "setlayeranchor", "setlayerborder", "setlayerdepth", "setlayerfilter",
    "setlayername", "setlayerpalette", "setlayerpen", "setlayershadow",
    "setlayerstyle", "setlayertint", "setlayertransparency",
    "setlayertransparentpen", "setlayervolume", "setlayerzpos",
    "setlinecap", "setlinejoin", "setlinewidth", "setlistitems",
    "setmargins", "setmaskmode", "setmastervolume", "setmetatable",
    "setmiterlimit", "setmusicvolume", "setnetworkprotocol",
    "setnetworktimeout", "setobjectdata", "setpalette", "setpalettedepth",
    "setpalettemode", "setpalettepen", "setpalettetransparentpen",
    "setpanning", "setparity", "setpen", "setpitch", "setpointer", "setrts",
    "setscreentitle", "setserializemode", "setserializeoptions",
    "setshadowpen", "setspritezpos", "setstandardiconimage",
    "setstandardpalette", "setstopbits", "setsubtitle", "settimeout",
    "settimerelapse", "settitle", "settransparentpen",
    "settransparentthreshold", "settrayicon", "settraymenu", "setvartype",
    "setvectorengine", "setvideoposition", "setvideosize", "setvideovolume",
    "setvolume", "setwbicon", "sgn", "sha1", "sha1str", "sharpenbrush",
    "shl", "showconsolecursor", "showdirectory", "showdisplay",
    "showkeyboard", "showlayer", "showlayerfx", "shownotification",
    "showpointer", "showringhiomessage", "showscreen", "showtoast", "shr",
    "sin", "skalierungssysteme", "sleep", "solarizebrush",
    "solarizepalette", "sort", "splitstr", "sqrt", "startconsolecolormode",
    "startpath", "startsubpath", "startswith", "starttimer", "stopanim",
    "stopchannel", "stoplayer", "stopmodule", "stopmusic", "stopsample",
    "stoptimer", "stopvideo", "stringrequest", "stringtofile", "stripstr",
    "strlen", "strstr", "strtoarray", "sub", "swaplayers", "swirlbrush",
    "systemrequest", "tableitems", "tabletomem", "tan", "textextent",
    "textformatierungen", "textheight", "textout", "textwidth",
    "timerelapsed", "timestamptodate", "tintbrush", "tintpalette",
    "tohostname", "toip", "tonumber", "tostring", "touchconsolewindow",
    "touserdata", "transformbox", "transformbrush", "transformlayer",
    "transformpoint", "transformtextobject", "translatelayer",
    "translatepath", "trimbrush", "trimstr", "undefinevirtualstringfile",
    "undo", "undofx", "ungrouplayer", "unleftstr", "unmidstr", "unpack",
    "unrightstr", "unsetenv", "uploadfile", "upperstr", "usecarriagereturn",
    "usefont", "useformattags", "utctodate", "val", "validatedate",
    "validatestr", "vektoranimationen", "vektorgrafikplugin",
    "vektorpinsel", "vibrate", "vwait", "wait", "waitanimend", "waitevent",
    "waitkey", "waitkeydown", "waitleftmouse", "waitmidmouse",
    "waitmusicend", "waitpatternposition", "waitrightmouse",
    "waitsampleend", "waitsongposition", "waittimer", "waterripplebrush",
    "whilekeydown", "whilemousedown", "whilemouseon", "whilerightmousedown",
    "wrap", "writeanimframe", "writebrushpixel", "writebyte", "writebytes",
    "writechr", "writefloat", "writefunction", "writeint", "writeline",
    "writemem", "writemusicstream", "writepen", "writeregistrykey",
    "writeserialdata", "writeshort", "writestring", "writetable"
};

static BOOL IsHwHex(UBYTE c)
{
    return IsHex(c);
}

/*
 * Kommentare: ";" bis Zeilenende und Blockkommentar mit Sternchen-Schraegstrich
 * (auch mitten in der Zeile, ueber mehrere Zeilen). Zeichenketten: "..."
 * mit Backslash-Escapes (Backslash am Zeilenende setzt die Zeichenkette fort)
 * und doppelte eckige Klammern (mehrzeilig, ohne Escapes). Zahlen: Dezimal,
 * $FF, 0xFF, 2.5e5. Praeprozessor: @NAME. Konstanten: #NAME.
 */
static ULONG LineHollywood(struct HL *h, ULONG state)
{
    const UBYTE *s = h->s;
    ULONG len = h->len, i = 0, mode = ST_MODE(state);
    BOOL afterFunc = FALSE;

    if (mode == ST_BLOCK)
    {
        ULONG e = FindStarSlash(h, 0);

        if (e > len)
        {
            Emit(h, 0, len, AVIBE_TOK_COMMENT);
            return state;
        }
        Emit(h, 0, e, AVIBE_TOK_COMMENT);
        i = e;
    }
    else if (mode == ST_LONGSTR)
    {
        ULONG e = 0;

        while (e + 1 < len && !(s[e] == ']' && s[e + 1] == ']'))
            e++;
        if (e + 1 >= len)
        {
            Emit(h, 0, len, AVIBE_TOK_STRING);
            return state;
        }
        Emit(h, 0, e + 2, AVIBE_TOK_STRING);
        i = e + 2;
    }
    else if (mode == ST_STRDQ)
    {
        BOOL cont;

        i = ScanQuoted(h, 0, '"', '\\', FALSE, &cont);
        Emit(h, 0, i, AVIBE_TOK_STRING);
        if (cont)
            return ST_MAKE(ST_STRDQ, 0);
    }

    while (i < len)
    {
        UBYTE c = s[i];

        if (IsSpace(c))
        {
            i++;
            continue;
        }

        if (c == ';')
        {
            Emit(h, i, len, AVIBE_TOK_COMMENT);
            return 0;
        }

        if (c == '/' && i + 1 < len && s[i + 1] == '*')
        {
            ULONG e = FindStarSlash(h, i + 2);

            if (e > len)
            {
                Emit(h, i, len, AVIBE_TOK_COMMENT);
                return ST_MAKE(ST_BLOCK, 0);
            }
            Emit(h, i, e, AVIBE_TOK_COMMENT);
            i = e;
            continue;
        }

        if (c == '[' && i + 1 < len && s[i + 1] == '[')
        {
            ULONG e = i + 2;

            while (e + 1 < len && !(s[e] == ']' && s[e + 1] == ']'))
                e++;
            if (e + 1 >= len)
            {
                Emit(h, i, len, AVIBE_TOK_STRING);
                return ST_MAKE(ST_LONGSTR, 0);
            }
            Emit(h, i, e + 2, AVIBE_TOK_STRING);
            i = e + 2;
            continue;
        }

        if (c == '"')
        {
            BOOL cont;
            ULONG e = ScanQuoted(h, i + 1, '"', '\\', FALSE, &cont);

            Emit(h, i, e, AVIBE_TOK_STRING);
            i = e;
            if (cont)
                return ST_MAKE(ST_STRDQ, 0);
            continue;
        }

        if (c == '@' && i + 1 < len && IsIdStart(s[i + 1]))
        {
            ULONG e = i + 1;

            while (e < len && IsIdChar(s[e]))
                e++;
            Emit(h, i, e, AVIBE_TOK_PREPROC);
            i = e;
            afterFunc = FALSE;
            continue;
        }

        if (c == '#' && i + 1 < len && IsIdStart(s[i + 1]))
        {
            ULONG e = i + 1;

            while (e < len && IsIdChar(s[e]))
                e++;
            Emit(h, i, e, AVIBE_TOK_CONSTANT);
            i = e;
            continue;
        }

        if (c == '$' && i + 1 < len && IsHwHex(s[i + 1]))
        {
            ULONG e = i + 1;

            while (e < len && IsHwHex(s[e]))
                e++;
            Emit(h, i, e, AVIBE_TOK_NUMBER);
            i = e;
            continue;
        }

        if (IsDigit(c) || (c == '.' && i + 1 < len && IsDigit(s[i + 1])))
        {
            ULONG e = ScanNumber(h, i, FALSE);

            Emit(h, i, e, AVIBE_TOK_NUMBER);
            i = e;
            continue;
        }

        if (IsIdStart(c))
        {
            ULONG e = i + 1, n;
            ULONG type = AVIBE_TOK_NORMAL;
            BOOL wasFunc = afterFunc;

            while (e < len && IsIdChar(s[e]))
                e++;
            n = e - i;
            afterFunc = FALSE;

            if (wasFunc)
                type = AVIBE_TOK_FUNCTION;
            else if (IN(hwKeywords, s + i, n, TRUE))
            {
                type = AVIBE_TOK_KEYWORD;
                if (n == 8)
                    afterFunc = (CmpWord(s + i, 8, "function", TRUE) == 0);
            }
            else if (IN(hwConstants, s + i, n, TRUE))
                type = AVIBE_TOK_CONSTANT;
            else if (IN(hwFunctions, s + i, n, TRUE) || NextNonSpace(h, e) == '(')
                type = AVIBE_TOK_FUNCTION;

            Emit(h, i, e, type);
            i = e;
            continue;
        }

        i++;
    }

    return 0;
}

/* ------------------------------------------------------------------ */
/* Python (2.5)                                                        */
/* ------------------------------------------------------------------ */

/* Schluesselwoerter von Python 2.5; "as" und "with" gehoeren dazu, weil
   sie in der Praxis (with_statement, import ... as) so benutzt werden. */
static const char *const pyKeywords[] =
{
    "and", "as", "assert", "break", "class", "continue", "def", "del",
    "elif", "else", "except", "exec", "finally", "for", "from", "global",
    "if", "import", "in", "is", "lambda", "not", "or", "pass", "print",
    "raise", "return", "try", "while", "with", "yield"
};

static const char *const pyConstants[] =
{
    "Ellipsis", "False", "None", "NotImplemented", "True", "__debug__"
};

/* Eingebaute Typen, Ausnahmen und die ueblichen Namen self/cls. */
static const char *const pyTypes[] =
{
    "ArithmeticError", "AssertionError", "AttributeError", "BaseException",
    "DeprecationWarning", "EOFError", "EnvironmentError", "Exception",
    "FloatingPointError", "FutureWarning", "GeneratorExit", "IOError",
    "ImportError", "ImportWarning", "IndentationError", "IndexError",
    "KeyError", "KeyboardInterrupt", "LookupError", "MemoryError",
    "NameError", "NotImplementedError", "OSError", "OverflowError",
    "PendingDeprecationWarning", "ReferenceError", "RuntimeError",
    "RuntimeWarning", "StandardError", "StopIteration", "SyntaxError",
    "SyntaxWarning", "SystemError", "SystemExit", "TabError", "TypeError",
    "UnboundLocalError", "UnicodeDecodeError", "UnicodeEncodeError",
    "UnicodeError", "UnicodeTranslateError", "UnicodeWarning",
    "UserWarning", "ValueError", "Warning", "WindowsError",
    "ZeroDivisionError", "basestring", "bool", "classmethod", "cls",
    "complex", "dict", "file", "float", "frozenset", "int", "list", "long",
    "object", "property", "self", "set", "slice", "staticmethod", "str",
    "super", "tuple", "type", "unicode", "xrange"
};

/* Ende einer dreifach gequoteten Zeichenkette ab i; len+1: nicht gefunden. */
static ULONG PyTripleEnd(const struct HL *h, ULONG i, UBYTE q)
{
    const UBYTE *s = h->s;
    ULONG len = h->len;

    while (i < len)
    {
        if (s[i] == '\\')
        {
            i += 2;
            continue;
        }
        if (s[i] == q && i + 2 < len && s[i + 1] == q && s[i + 2] == q)
            return i + 3;
        i++;
    }

    return len + 1;
}

/* Zeichenkettenpraefix (u, r, ur, in beliebiger Schreibweise) bei i: Index des
   Anfuehrungszeichens oder 0 (kein String). */
static ULONG PyStringStart(const struct HL *h, ULONG i)
{
    ULONG j = i;

    while (j < h->len && j - i < 2 &&
           (h->s[j] == 'u' || h->s[j] == 'U' || h->s[j] == 'r' || h->s[j] == 'R'))
        j++;

    if (j < h->len && (h->s[j] == '"' || h->s[j] == '\''))
        return j + 1;       /* +1: 0 bleibt "kein String" */
    return 0;
}

static ULONG LinePython(struct HL *h, ULONG state)
{
    const UBYTE *s = h->s;
    ULONG len = h->len, i = 0, mode = ST_MODE(state);
    BOOL seen = FALSE;          /* schon etwas ausser Leerraum gesehen */
    BOOL afterDef = FALSE, afterClass = FALSE;

    if (mode == ST_LONGSTR)
    {
        UBYTE q = (ST_ARG(state) == 1) ? '\'' : '"';
        ULONG e = PyTripleEnd(h, 0, q);

        if (e > len)
        {
            Emit(h, 0, len, AVIBE_TOK_STRING);
            return state;
        }
        Emit(h, 0, e, AVIBE_TOK_STRING);
        i = e;
        seen = TRUE;
    }
    else if (mode == ST_STRDQ || mode == ST_STRSQ)
    {
        BOOL cont;
        UBYTE q = (mode == ST_STRDQ) ? '"' : '\'';

        i = ScanQuoted(h, 0, q, '\\', FALSE, &cont);
        Emit(h, 0, i, AVIBE_TOK_STRING);
        seen = TRUE;
        if (cont)
            return ST_MAKE(mode, 0);
    }

    while (i < len)
    {
        UBYTE c = s[i];
        ULONG q;

        if (IsSpace(c))
        {
            i++;
            continue;
        }

        if (c == '#')
        {
            Emit(h, i, len, AVIBE_TOK_COMMENT);
            return 0;
        }

        /* Dekorator: @name am Zeilenanfang */
        if (c == '@' && !seen)
        {
            ULONG e = i + 1;

            while (e < len && (IsIdChar(s[e]) || s[e] == '.'))
                e++;
            Emit(h, i, e, AVIBE_TOK_PREPROC);
            i = e;
            seen = TRUE;
            continue;
        }

        seen = TRUE;

        q = PyStringStart(h, i);
        if (q != 0)
        {
            ULONG qi = q - 1;       /* Index des Anfuehrungszeichens */
            UBYTE qc = s[qi];

            if (qi + 2 < len && s[qi + 1] == qc && s[qi + 2] == qc)
            {
                ULONG e = PyTripleEnd(h, qi + 3, qc);

                if (e > len)
                {
                    Emit(h, i, len, AVIBE_TOK_STRING);
                    return ST_MAKE(ST_LONGSTR, qc == '\'' ? 1 : 2);
                }
                Emit(h, i, e, AVIBE_TOK_STRING);
                i = e;
                continue;
            }
            else
            {
                BOOL cont;
                ULONG e = ScanQuoted(h, qi + 1, qc, '\\', FALSE, &cont);

                Emit(h, i, e, AVIBE_TOK_STRING);
                i = e;
                if (cont)
                    return ST_MAKE(qc == '"' ? ST_STRDQ : ST_STRSQ, 0);
                continue;
            }
        }

        if (IsDigit(c) || (c == '.' && i + 1 < len && IsDigit(s[i + 1])))
        {
            ULONG e = ScanNumber(h, i, FALSE);

            Emit(h, i, e, AVIBE_TOK_NUMBER);
            i = e;
            continue;
        }

        if (IsIdStart(c))
        {
            ULONG e = i + 1, n;
            ULONG type = AVIBE_TOK_NORMAL;
            BOOL wasDef = afterDef, wasClass = afterClass;

            while (e < len && IsIdChar(s[e]))
                e++;
            n = e - i;
            afterDef = afterClass = FALSE;

            if (wasDef)
                type = AVIBE_TOK_FUNCTION;
            else if (wasClass)
                type = AVIBE_TOK_TYPE;
            else if (IN(pyKeywords, s + i, n, FALSE))
            {
                type = AVIBE_TOK_KEYWORD;
                if (n == 3 && CmpWord(s + i, 3, "def", FALSE) == 0)
                    afterDef = TRUE;
                else if (n == 5 && CmpWord(s + i, 5, "class", FALSE) == 0)
                    afterClass = TRUE;
            }
            else if (IN(pyConstants, s + i, n, FALSE))
                type = AVIBE_TOK_CONSTANT;
            else if (IN(pyTypes, s + i, n, FALSE))
                type = AVIBE_TOK_TYPE;
            else if (NextNonSpace(h, e) == '(')
                type = AVIBE_TOK_FUNCTION;

            Emit(h, i, e, type);
            i = e;
            continue;
        }

        i++;
    }

    return 0;
}

/* ------------------------------------------------------------------ */
/* Oeffentliche Funktionen                                             */
/* ------------------------------------------------------------------ */
/* AmigaGuide                                                          */
/* ------------------------------------------------------------------ */

/* Woerter in @{ ... }: Attribute und Verweise (klein geschrieben). */
static const char *const agAttrs[] =
{
    "alink", "apen", "b", "bg", "body", "bpen", "close", "fg", "findent", "i",
    "jcenter", "jleft", "jright", "lindent", "line", "link", "par", "pard",
    "pari", "plain", "rx", "rxs", "system", "tab", "u", "ub", "ui", "uu"
};

/* Befehle, deren erstes Argument ein Knotenname ist. */
static const char *const agNodeCmds[] =
{
    "help", "index", "next", "node", "prev", "toc"
};

static BOOL IsGuideWordChar(UBYTE c)
{
    return !IsSpace(c) && c != '"' && c != '}';
}

/* i steht auf "@{": faerbt bis zur schliessenden Klammer, Rueckgabe dahinter. */
static ULONG GuideAttr(struct HL *h, ULONG i)
{
    const UBYTE *s = h->s;
    ULONG len = h->len, j = i + 2;
    BOOL target = FALSE;

    Emit(h, i, j, AVIBE_TOK_KEYWORD);

    while (j < len && s[j] != '}')
    {
        UBYTE c = s[j];

        if (c == '"')
        {
            BOOL cont;
            ULONG e = ScanQuoted(h, j + 1, '"', '\\', FALSE, &cont);

            Emit(h, j, e, AVIBE_TOK_STRING);
            j = e;
        }
        else if (IsSpace(c))
            j++;
        else
        {
            ULONG e = j;

            while (e < len && IsGuideWordChar(s[e]))
                e++;

            if (target)
            {
                Emit(h, j, e, IsDigit(c) ? AVIBE_TOK_NUMBER : AVIBE_TOK_LABEL);
                target = FALSE;
            }
            else if (IN(agAttrs, s + j, e - j, TRUE))
            {
                Emit(h, j, e, AVIBE_TOK_KEYWORD);
                target = (CmpWord(s + j, e - j, "link", TRUE) == 0 ||
                          CmpWord(s + j, e - j, "alink", TRUE) == 0 ||
                          CmpWord(s + j, e - j, "rx", TRUE) == 0 ||
                          CmpWord(s + j, e - j, "rxs", TRUE) == 0 ||
                          CmpWord(s + j, e - j, "system", TRUE) == 0);
            }
            else if (IsDigit(c))
                Emit(h, j, e, AVIBE_TOK_NUMBER);
            j = e;
        }
    }

    if (j < len)
    {
        Emit(h, j, j + 1, AVIBE_TOK_KEYWORD);
        j++;
    }

    return j;
}

static ULONG LineGuide(struct HL *h)
{
    const UBYTE *s = h->s;
    ULONG len = h->len, i = 0;
    BOOL command = FALSE, firstArg = FALSE;

    if (len > 1 && s[0] == '@' && (IsIdStart(s[1]) || s[1] == '$'))
    {
        ULONG e = 1;

        if (s[1] == '$')
        {
            Emit(h, 0, len, AVIBE_TOK_PREPROC);     /* @$VER: ... */
            return 0;
        }

        while (e < len && IsIdChar(s[e]))
            e++;

        if (CmpWord(s + 1, e - 1, "rem", TRUE) == 0 ||
            CmpWord(s + 1, e - 1, "remark", TRUE) == 0)
        {
            Emit(h, 0, len, AVIBE_TOK_COMMENT);
            return 0;
        }

        Emit(h, 0, e, AVIBE_TOK_PREPROC);
        firstArg = IN(agNodeCmds, s + 1, e - 1, TRUE);
        command = TRUE;
        i = e;
    }

    while (i < len)
    {
        UBYTE c = s[i];

        if (c == '\\' && i + 1 < len)
        {
            i += 2;
        }
        else if (c == '@' && i + 1 < len && s[i + 1] == '{')
        {
            i = GuideAttr(h, i);
        }
        else if (command && c == '"')
        {
            BOOL cont;
            ULONG e = ScanQuoted(h, i + 1, '"', '\\', FALSE, &cont);

            Emit(h, i, e, AVIBE_TOK_STRING);
            i = e;
            firstArg = FALSE;
        }
        else if (command && firstArg && !IsSpace(c))
        {
            ULONG e = i;

            while (e < len && !IsSpace(s[e]) && s[e] != '"')
                e++;
            Emit(h, i, e, AVIBE_TOK_LABEL);
            i = e;
            firstArg = FALSE;
        }
        else if (command && IsDigit(c))
        {
            ULONG e = i;

            while (e < len && IsDigit(s[e]))
                e++;
            Emit(h, i, e, AVIBE_TOK_NUMBER);
            i = e;
        }
        else
            i++;
    }

    return 0;
}

/* ------------------------------------------------------------------ */
/* HTML                                                                */
/* ------------------------------------------------------------------ */

static BOOL IsHtmlNameChar(UBYTE c)
{
    return IsIdChar(c) || c == '-' || c == ':' || c == '.';
}

/* Sucht "-->" ab i; Rueckgabe Index des "-" oder len (nicht gefunden). */
static ULONG FindHtmlCommentEnd(const struct HL *h, ULONG i)
{
    ULONG j;

    for (j = i; j + 2 < h->len; j++)
        if (h->s[j] == '-' && h->s[j + 1] == '-' && h->s[j + 2] == '>')
            return j;

    return h->len;
}

/* Innerhalb eines Tags ab i bis zum ">"; *closed zeigt, ob es auf dieser Zeile endet. */
static ULONG HtmlTag(struct HL *h, ULONG i, BOOL *closed)
{
    const UBYTE *s = h->s;
    ULONG len = h->len;

    *closed = FALSE;

    while (i < len)
    {
        UBYTE c = s[i];

        if (c == '>')
        {
            Emit(h, i, i + 1, AVIBE_TOK_KEYWORD);
            *closed = TRUE;
            return i + 1;
        }
        if (c == '/' && i + 1 < len && s[i + 1] == '>')
        {
            Emit(h, i, i + 2, AVIBE_TOK_KEYWORD);
            *closed = TRUE;
            return i + 2;
        }
        if (c == '"' || c == '\'')
        {
            BOOL cont;
            ULONG e = ScanQuoted(h, i + 1, c, 0, FALSE, &cont);

            Emit(h, i, e, AVIBE_TOK_STRING);
            i = e;
        }
        else if (c == '=')
        {
            i++;
            while (i < len && IsSpace(s[i]))
                i++;
            if (i < len && s[i] != '"' && s[i] != '\'' && s[i] != '>')
            {
                ULONG e = i;

                while (e < len && !IsSpace(s[e]) && s[e] != '>')
                    e++;
                Emit(h, i, e, AVIBE_TOK_STRING);
                i = e;
            }
        }
        else if (IsHtmlNameChar(c))
        {
            ULONG e = i;

            while (e < len && IsHtmlNameChar(s[e]))
                e++;
            Emit(h, i, e, AVIBE_TOK_VARIABLE);
            i = e;
        }
        else
            i++;
    }

    return len;
}

static ULONG LineHtml(struct HL *h, ULONG state)
{
    const UBYTE *s = h->s;
    ULONG len = h->len, i = 0, mode = ST_MODE(state);
    BOOL closed;

    if (mode == ST_BLOCK)
    {
        ULONG e = FindHtmlCommentEnd(h, 0);

        if (e >= len)
        {
            Emit(h, 0, len, AVIBE_TOK_COMMENT);
            return ST_MAKE(ST_BLOCK, 0);
        }
        Emit(h, 0, e + 3, AVIBE_TOK_COMMENT);
        i = e + 3;
    }
    else if (mode == ST_TAG)
    {
        i = HtmlTag(h, 0, &closed);
        if (!closed)
            return ST_MAKE(ST_TAG, 0);
    }

    while (i < len)
    {
        UBYTE c = s[i];

        if (c == '<' && i + 3 < len && s[i + 1] == '!' && s[i + 2] == '-' &&
            s[i + 3] == '-')
        {
            ULONG e = FindHtmlCommentEnd(h, i + 4);

            if (e >= len)
            {
                Emit(h, i, len, AVIBE_TOK_COMMENT);
                return ST_MAKE(ST_BLOCK, 0);
            }
            Emit(h, i, e + 3, AVIBE_TOK_COMMENT);
            i = e + 3;
        }
        else if (c == '<' && i + 1 < len && (s[i + 1] == '!' || s[i + 1] == '?'))
        {
            ULONG e = i + 2;

            while (e < len && s[e] != '>')
                e++;
            if (e < len)
                e++;
            Emit(h, i, e, AVIBE_TOK_PREPROC);
            i = e;
        }
        else if (c == '<' && i + 1 < len &&
                 (IsIdStart(s[i + 1]) || (s[i + 1] == '/' && i + 2 < len &&
                                          IsIdStart(s[i + 2]))))
        {
            ULONG e = i + 1;

            if (s[e] == '/')
                e++;
            while (e < len && IsHtmlNameChar(s[e]))
                e++;
            Emit(h, i, e, AVIBE_TOK_KEYWORD);
            i = HtmlTag(h, e, &closed);
            if (!closed)
                return ST_MAKE(ST_TAG, 0);
        }
        else if (c == '&')
        {
            ULONG e = i + 1;

            if (e < len && s[e] == '#')
                e++;
            while (e < len && IsIdChar(s[e]))
                e++;
            if (e < len && s[e] == ';' && e > i + 1)
            {
                Emit(h, i, e + 1, AVIBE_TOK_CONSTANT);
                i = e + 1;
            }
            else
                i++;
        }
        else
            i++;
    }

    return 0;
}

/* ------------------------------------------------------------------ */

ULONG AvibeHighlightLine(ULONG lang, CONST_STRPTR text, ULONG length,
                         ULONG state, struct AvibeToken *tokens,
                         ULONG maxTokens, ULONG *count)
{
    struct HL h;
    ULONG result = 0;

    h.s = (const UBYTE *)text;
    h.len = (text != NULL) ? TrimEol(h.s, length) : 0;
    h.tok = tokens;
    h.max = (tokens != NULL) ? maxTokens : 0;
    h.n = 0;

    switch (lang)
    {
        case AVIBE_LANG_C:      result = LineC(&h, state); break;
        case AVIBE_LANG_SHELL:  result = LineShell(&h); break;
        case AVIBE_LANG_REXX:   result = LineRexx(&h, state); break;
        case AVIBE_LANG_MAKE:   result = LineMake(&h, state); break;
        case AVIBE_LANG_ASM:    result = LineAsm(&h, state); break;
        case AVIBE_LANG_LUA:    result = LineLua(&h, state); break;
        case AVIBE_LANG_PYTHON: result = LinePython(&h, state); break;
        case AVIBE_LANG_GUIDE:  result = LineGuide(&h); break;
        case AVIBE_LANG_HTML:   result = LineHtml(&h, state); break;
        case AVIBE_LANG_HOLLYWOOD: result = LineHollywood(&h, state); break;
        default:                result = 0; break;
    }

    if (count != NULL)
        *count = h.n;

    return result;
}

CONST_STRPTR AvibeHighlightLanguageName(ULONG lang)
{
    switch (lang)
    {
        case AVIBE_LANG_C:      return "C/C++";
        case AVIBE_LANG_SHELL:  return "AmigaShell";
        case AVIBE_LANG_REXX:   return "ARexx";
        case AVIBE_LANG_MAKE:   return "Makefile";
        case AVIBE_LANG_ASM:    return "Assembler";
        case AVIBE_LANG_LUA:    return "Lua";
        case AVIBE_LANG_PYTHON: return "Python";
        case AVIBE_LANG_GUIDE:  return "AmigaGuide";
        case AVIBE_LANG_HTML:   return "HTML";
        case AVIBE_LANG_HOLLYWOOD: return "Hollywood";
        default:                return "Text";
    }
}

/* Vergleich ohne Beachtung der Gross-/Kleinschreibung (ASCII). */
static BOOL SameNoCase(const char *a, const char *b)
{
    while (*a != 0 && *b != 0)
    {
        if (Lower((UBYTE)*a) != Lower((UBYTE)*b))
            return FALSE;
        a++;
        b++;
    }

    return *a == 0 && *b == 0;
}

ULONG AvibeHighlightLanguageFromName(CONST_STRPTR name)
{
    static const struct { const char *ext; ULONG lang; } exts[] =
    {
        { "c", AVIBE_LANG_C },       { "h", AVIBE_LANG_C },
        { "cc", AVIBE_LANG_C },      { "cpp", AVIBE_LANG_C },
        { "cxx", AVIBE_LANG_C },     { "c++", AVIBE_LANG_C },
        { "hh", AVIBE_LANG_C },      { "hpp", AVIBE_LANG_C },
        { "hxx", AVIBE_LANG_C },     { "inl", AVIBE_LANG_C },
        { "script", AVIBE_LANG_SHELL }, { "scr", AVIBE_LANG_SHELL },
        { "rexx", AVIBE_LANG_REXX }, { "rx", AVIBE_LANG_REXX },
        { "mk", AVIBE_LANG_MAKE },   { "make", AVIBE_LANG_MAKE },
        { "mak", AVIBE_LANG_MAKE },
        { "s", AVIBE_LANG_ASM },     { "asm", AVIBE_LANG_ASM },
        { "i", AVIBE_LANG_ASM },
        { "lua", AVIBE_LANG_LUA },
        { "py", AVIBE_LANG_PYTHON }, { "pyw", AVIBE_LANG_PYTHON },
        { "guide", AVIBE_LANG_GUIDE }, { "amigaguide", AVIBE_LANG_GUIDE },
        { "html", AVIBE_LANG_HTML }, { "htm", AVIBE_LANG_HTML },
        { "xhtml", AVIBE_LANG_HTML }, { "xml", AVIBE_LANG_HTML },
        { "hws", AVIBE_LANG_HOLLYWOOD }
    };
    static const struct { const char *name; ULONG lang; } names[] =
    {
        { "makefile", AVIBE_LANG_MAKE }, { "gnumakefile", AVIBE_LANG_MAKE },
        { "smakefile", AVIBE_LANG_MAKE }, { "dmakefile", AVIBE_LANG_MAKE },
        { "user-startup", AVIBE_LANG_SHELL },
        { "startup-sequence", AVIBE_LANG_SHELL },
        { "shell-startup", AVIBE_LANG_SHELL }
    };
    const char *base, *p, *dot = NULL;
    ULONG k;
    char ext[8];

    if (name == NULL)
        return AVIBE_LANG_NONE;

    base = name;
    for (p = name; *p != 0; p++)
        if (*p == '/' || *p == ':')
            base = p + 1;

    for (k = 0; k < LISTSIZE(names); k++)
        if (SameNoCase(base, names[k].name))
            return names[k].lang;

    for (p = base; *p != 0; p++)
        if (*p == '.')
            dot = p;

    if (dot == NULL || dot == base)
        return AVIBE_LANG_NONE;

    dot++;
    for (k = 0; dot[k] != 0; k++)
    {
        if (k + 1 >= sizeof(ext))
            return AVIBE_LANG_NONE;
        ext[k] = (char)Lower((UBYTE)dot[k]);
    }
    ext[k] = 0;

    for (k = 0; k < LISTSIZE(exts); k++)
        if (SameNoCase(ext, exts[k].ext))
            return exts[k].lang;

    return AVIBE_LANG_NONE;
}
