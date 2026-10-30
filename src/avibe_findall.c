#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <exec/memory.h>
#include <exec/exectags.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>
#include <libraries/asl.h>
#include <mui/TextEditor_mcc.h>
#include <mui/NList_mcc.h>
#include <mui/NListview_mcc.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <stdio.h>
#include <string.h>

#include "avibe_editor.h"
#include "avibe_file.h"
#include "avibe_projectfile.h"
#include "avibe_findall.h"
#include "avibe_regex.h"
#include "avibe_ui_state.h"
#include "avibe_workspace.h"

#define AVIBE_FINDALL_MAXFILE   (8UL * 1024UL * 1024UL)
#define AVIBE_FINDALL_MAXDEPTH  16
#define AVIBE_FINDALL_LINEMAX   1024
#define AVIBE_FINDALL_NEEDLEMAX 128

/* Arbeitszustand eines Such- oder Ersetzlaufs. */
struct AvibeFindRun
{
    struct AvibeFindAll *fa;
    struct AvibeWorkspace *ws;
    char needle[AVIBE_FINDALL_NEEDLEMAX];
    ULONG nlen;
    BOOL caseSensitive;
    BOOL dosMode;
    BOOL regexMode;
    BOOL regexLimit;      /* Muster zu aufwendig, Lauf abgebrochen */
    struct AvibeRegex *re;
    char dosPattern[2 * AVIBE_FINDALL_NEEDLEMAX + 32];
    char replacement[256];
    ULONG rlen;
    BOOL backup;
    char filePattern[512];
    BOOL replaceMode;     /* Dateien ersetzen statt suchen */
    BOOL projectMode;     /* Bereich "Projektordner": Build-Dateien auslassen */
    ULONG matches;        /* gefundene Treffer */
    ULONG files;          /* Dateien/Dokumente mit Treffern */
    ULONG replaced;       /* durchgefuehrte Ersetzungen */
    ULONG replacedFiles;
    ULONG errors;
    ULONG skipped;        /* Binaerdateien, zu grosse Dateien */
};

/* ------------------------------------------------------------------------ */
/* Textsuche                                                                */
/* ------------------------------------------------------------------------ */

static UBYTE AvibeFold(UBYTE c)
{
    if (c >= 'A' && c <= 'Z')
        return (UBYTE)(c + 32);
    if (c >= 0xC0 && c <= 0xDE && c != 0xD7)
        return (UBYTE)(c + 32);
    return c;
}

/* Naechstes Vorkommen ab start; -1, wenn keines. */
static LONG AvibeFindBytes(const UBYTE *text, ULONG length, ULONG start,
                           const char *needle, ULONG nlen, BOOL cs)
{
    ULONG i;
    ULONG j;

    if (nlen == 0 || length < nlen)
        return -1;

    for (i = start; i + nlen <= length; i++)
    {
        for (j = 0; j < nlen; j++)
        {
            UBYTE a = text[i + j];
            UBYTE b = (UBYTE)needle[j];

            if (!cs)
            {
                a = AvibeFold(a);
                b = AvibeFold(b);
            }
            if (a != b)
                break;
        }
        if (j == nlen)
            return (LONG)i;
    }
    return -1;
}

/* Naechster Treffer ab pos: 1 gefunden (caps[0], caps[1]), sonst 0. */
static int AvibeNextMatch(struct AvibeFindRun *run, const UBYTE *text,
                          ULONG length, ULONG pos, LONG caps[AVIBE_REGEX_CAPS])
{
    if (run->regexMode)
    {
        int result = AvibeRegexSearch(run->re, text, length, pos, caps);

        if (result < 0)
        {
            run->regexLimit = TRUE;
            return 0;
        }
        return result;
    }
    else
    {
        LONG off = AvibeFindBytes(text, length, pos, run->needle, run->nlen,
                                  run->caseSensitive);

        if (off < 0)
            return 0;
        caps[0] = off;
        caps[1] = off + (LONG)run->nlen;
        return 1;
    }
}

/* Nach einem Treffer weiter: leere Treffer rutschen um ein Zeichen vor. */
static ULONG AvibeAfterMatch(const LONG caps[AVIBE_REGEX_CAPS])
{
    return caps[1] > caps[0] ? (ULONG)caps[1] : (ULONG)caps[1] + 1;
}

static ULONG AvibeCountMatches(struct AvibeFindRun *run, const UBYTE *text,
                               ULONG length)
{
    ULONG count = 0;
    ULONG pos = 0;
    LONG caps[AVIBE_REGEX_CAPS];

    while (pos <= length && AvibeNextMatch(run, text, length, pos, caps))
    {
        count++;
        pos = AvibeAfterMatch(caps);
    }
    return count;
}

/* Wachsender Ausgabepuffer fuer den ersetzten Text. */
struct AvibeBuf
{
    STRPTR data;
    ULONG used;
    ULONG size;
    BOOL failed;
};

static void AvibeBufAppend(struct AvibeBuf *buf, const char *data, ULONG n)
{
    if (buf->failed || n == 0)
        return;
    if (buf->used + n + 1 > buf->size)
    {
        ULONG size = buf->size == 0 ? 4096 : buf->size;
        STRPTR grown;

        while (size < buf->used + n + 1)
            size *= 2;
        grown = (STRPTR)AllocVecTags(size, AVT_Type, MEMF_PRIVATE, TAG_DONE);
        if (grown == NULL)
        {
            buf->failed = TRUE;
            return;
        }
        if (buf->data != NULL)
        {
            memcpy(grown, buf->data, buf->used);
            FreeVec(buf->data);
        }
        buf->data = grown;
        buf->size = size;
    }
    memcpy(buf->data + buf->used, data, n);
    buf->used += n;
}

/*
 * Ersetzungstext fuer einen Treffer anhaengen. Im Regex-Modus: $0 oder $&
 * (ganzer Treffer), $1..$9 (Gruppen), $$ ($), \n \t \r \\ ; sonst wortwoertlich.
 */
static void AvibeAppendReplacement(const struct AvibeFindRun *run,
                                   const UBYTE *text, const LONG *caps,
                                   struct AvibeBuf *buf)
{
    ULONG i;

    if (!run->regexMode)
    {
        AvibeBufAppend(buf, run->replacement, run->rlen);
        return;
    }

    for (i = 0; i < run->rlen; i++)
    {
        char c = run->replacement[i];

        if (c == '$' && i + 1 < run->rlen)
        {
            char d = run->replacement[i + 1];

            if (d == '$')
            {
                AvibeBufAppend(buf, "$", 1);
                i++;
                continue;
            }
            if (d == '&' || (d >= '0' && d <= '9'))
            {
                ULONG group = d == '&' ? 0 : (ULONG)(d - '0');

                if (caps[2 * group] >= 0 && caps[2 * group + 1] >= 0)
                    AvibeBufAppend(buf, (const char *)text + caps[2 * group],
                                   (ULONG)(caps[2 * group + 1] - caps[2 * group]));
                i++;
                continue;
            }
        }
        else if (c == '\\' && i + 1 < run->rlen)
        {
            char d = run->replacement[i + 1];
            const char *out = NULL;

            if (d == 'n')
                out = "\n";
            else if (d == 't')
                out = "\t";
            else if (d == 'r')
                out = "\r";
            else if (d == '\\')
                out = "\\";
            if (out != NULL)
            {
                AvibeBufAppend(buf, out, 1);
                i++;
                continue;
            }
        }
        AvibeBufAppend(buf, &c, 1);
    }
}

/* Text mit allen Ersetzungen aufbauen (mit FreeVec freigeben). */
static STRPTR AvibeBuildReplaced(struct AvibeFindRun *run, const UBYTE *text,
                                 ULONG length)
{
    struct AvibeBuf buf = { NULL, 0, 0, FALSE };
    ULONG pos = 0;
    ULONG copied = 0;
    LONG caps[AVIBE_REGEX_CAPS];

    while (pos <= length && AvibeNextMatch(run, text, length, pos, caps))
    {
        AvibeBufAppend(&buf, (const char *)text + copied,
                       (ULONG)caps[0] - copied);
        AvibeAppendReplacement(run, text, caps, &buf);
        copied = (ULONG)caps[1];
        pos = AvibeAfterMatch(caps);
    }
    if (run->regexLimit)
        buf.failed = TRUE;
    AvibeBufAppend(&buf, (const char *)text + copied, length - copied);
    AvibeBufAppend(&buf, "", 1);          /* Abschluss-NUL */
    if (buf.failed)
    {
        if (buf.data != NULL)
            FreeVec(buf.data);
        return NULL;
    }
    return buf.data;
}

/* ------------------------------------------------------------------------ */
/* Treffer                                                                  */
/* ------------------------------------------------------------------------ */

static void AvibeAddHit(struct AvibeFindRun *run, LONG slot, CONST_STRPTR path,
                        CONST_STRPTR name, LONG line, LONG col,
                        const UBYTE *lineText, ULONG avail)
{
    struct AvibeFindAll *fa = run->fa;
    struct AvibeFindHit *hit;
    char excerpt[121];
    ULONG n = 0;
    ULONG i = 0;

    if (fa->hitCount >= AVIBE_FINDALL_MAXHITS)
    {
        fa->truncated = TRUE;
        return;
    }

    while (i < avail && (lineText[i] == ' ' || lineText[i] == '\t'))
        i++;
    for (; i < avail && n < sizeof(excerpt) - 1; i++)
    {
        UBYTE c = lineText[i];

        if (c == '\n' || c == '\r')
            break;
        excerpt[n++] = (char)(c < 0x20 ? ' ' : c);
    }
    excerpt[n] = '\0';

    hit = &fa->hits[fa->hitCount++];
    hit->slot = slot;
    hit->line = line;
    hit->col = col;
    snprintf(hit->path, sizeof(hit->path), "%s", path != NULL ? path : "");
    snprintf(hit->label, sizeof(hit->label), "%s:%ld: %s", name, (long)line,
             excerpt);
}

/* Einen Textpuffer durchsuchen und die Treffer eintragen. */
static ULONG AvibeScanBuffer(struct AvibeFindRun *run, const UBYTE *text,
                             ULONG length, LONG slot, CONST_STRPTR path,
                             CONST_STRPTR name)
{
    ULONG found = 0;

    if (!run->dosMode)
    {
        ULONG pos = 0;
        ULONG scanned = 0;
        ULONG lineStart = 0;
        LONG line = 1;
        LONG lastHitLine = 0;
        LONG caps[AVIBE_REGEX_CAPS];

        while (pos <= length && AvibeNextMatch(run, text, length, pos, caps))
        {
            ULONG off = (ULONG)caps[0];

            for (; scanned < off; scanned++)
            {
                if (text[scanned] == '\n')
                {
                    line++;
                    lineStart = scanned + 1;
                }
            }
            found++;
            if (line != lastHitLine)
            {
                AvibeAddHit(run, slot, path, name, line,
                            (LONG)(off - lineStart) + 1,
                            text + lineStart, length - lineStart);
                lastHitLine = line;
            }
            pos = AvibeAfterMatch(caps);
        }
    }
    else
    {
        ULONG start = 0;
        LONG line = 1;

        while (start < length)
        {
            ULONG end = start;
            char buffer[AVIBE_FINDALL_LINEMAX];
            ULONG n;

            while (end < length && text[end] != '\n')
                end++;
            n = end - start;
            if (n > sizeof(buffer) - 1)
                n = sizeof(buffer) - 1;
            memcpy(buffer, text + start, n);
            if (n > 0 && buffer[n - 1] == '\r')
                n--;
            buffer[n] = '\0';

            if (run->caseSensitive ? MatchPattern(run->dosPattern, buffer)
                                   : MatchPatternNoCase(run->dosPattern, buffer))
            {
                found++;
                AvibeAddHit(run, slot, path, name, line, 1, text + start,
                            end - start);
            }
            start = end + 1;
            line++;
        }
    }

    if (found > 0)
    {
        run->matches += found;
        run->files++;
    }
    return found;
}

static struct AvibeDocument *AvibeFindDocByPath(struct AvibeWorkspace *ws,
                                                CONST_STRPTR path)
{
    ULONG i;

    for (i = 0; i < ws->count; i++)
    {
        if (ws->docs[i]->path != NULL && AvibeFileIsSame(ws->docs[i]->path, path))
            return ws->docs[i];
    }
    return NULL;
}

/* Alle Treffer eines offenen Dokuments im Editor ersetzen (rueckgaengig machbar). */
static ULONG AvibeReplaceInEditor(struct AvibeFindRun *run, Object *editor,
                                  ULONG expected)
{
    ULONG flags = run->caseSensitive ? MUIF_TextEditor_Search_CaseSensitive : 0;
    ULONG done = 0;
    BOOL found;

    found = (BOOL)DoMethod(editor, MUIM_TextEditor_Search, run->needle,
                           flags | MUIF_TextEditor_Search_FromTop);
    while (found && done < expected)
    {
        if (!DoMethod(editor, MUIM_TextEditor_Replace, run->replacement, 0))
            break;
        done++;
        found = (BOOL)DoMethod(editor, MUIM_TextEditor_Search, run->needle,
                               flags | MUIF_TextEditor_Search_Next);
    }
    return done;
}

static void AvibeProcessOpenDocument(struct AvibeFindRun *run,
                                     struct AvibeDocument *doc)
{
    STRPTR text = AvibeEditorExportText(doc->editor);

    if (text == NULL)
    {
        run->errors++;
        return;
    }

    if (!run->replaceMode)
        AvibeScanBuffer(run, (const UBYTE *)text, strlen(text), doc->slot,
                        doc->path, doc->label);
    else
    {
        ULONG length = (ULONG)strlen(text);
        ULONG count = AvibeCountMatches(run, (const UBYTE *)text, length);

        if (count > 0)
        {
            ULONG done = 0;

            AvibeWorkspaceActivateDocument(run->ws, doc);
            if (run->regexMode)
            {
                /* Regex: neuen Text bauen und den ganzen Inhalt in einem
                   (rueckgaengig machbaren) Schritt ersetzen. */
                STRPTR replaced = AvibeBuildReplaced(run, (const UBYTE *)text,
                                                     length);

                if (replaced != NULL)
                {
                    DoMethod(doc->editor, MUIM_TextEditor_MarkText, 0, 0, 0,
                             MUIV_TextEditor_MarkText_All);
                    if (DoMethod(doc->editor, MUIM_TextEditor_Replace, replaced,
                                 0))
                        done = count;
                    FreeVec(replaced);
                }
            }
            else
                done = AvibeReplaceInEditor(run, doc->editor, count);
            run->replaced += done;
            if (done > 0)
                run->replacedFiles++;
            if (done != count)
                run->errors++;
        }
    }
    if (text != NULL)
        FreeVec(text);
}

/* Eine Datei auf der Platte bearbeiten (suchen oder ersetzen). */
static void AvibeProcessFile(struct AvibeFindRun *run, CONST_STRPTR path,
                             CONST_STRPTR name)
{
    struct AvibeDocument *doc = AvibeFindDocByPath(run->ws, path);
    STRPTR contents = NULL;
    ULONG length = 0;
    LONG dosError = 0;

    (void)name;

    /* Offene Dateien zaehlen mit dem Stand des Editors, nicht der Platte. */
    if (doc != NULL)
    {
        AvibeProcessOpenDocument(run, doc);
        return;
    }

    if (!AvibeFileRead(path, &contents, &length, &dosError))
    {
        run->errors++;
        return;
    }
    if (length > AVIBE_FINDALL_MAXFILE || memchr(contents, 0, length) != NULL)
    {
        run->skipped++;
        AvibeFileFree(contents);
        return;
    }

    if (!run->replaceMode)
    {
        /* Im Projekt zeigt die Trefferliste Pfade relativ zum Projektordner. */
        CONST_STRPTR label = path;

        if (run->projectMode && AvibeProjectIsInside(path, run->fa->projectDir))
        {
            label = path + strlen(run->fa->projectDir);
            while (*label == '/')
                label++;
        }
        AvibeScanBuffer(run, (const UBYTE *)contents, length, -1, path, label);
    }
    else
    {
        ULONG count = AvibeCountMatches(run, (const UBYTE *)contents, length);

        if (count > 0)
        {
            STRPTR replaced = AvibeBuildReplaced(
                run, (const UBYTE *)contents, length);
            BOOL ok = replaced != NULL;

            if (ok && run->backup)
            {
                char backup[AVIBE_FINDALL_PATHLEN + 8];

                snprintf(backup, sizeof(backup), "%s.bak", path);
                ok = AvibeFileWrite(backup, contents, &dosError);
            }
            if (ok)
                ok = AvibeFileWrite(path, replaced, &dosError);

            if (ok)
            {
                run->replaced += count;
                run->replacedFiles++;
            }
            else
                run->errors++;
            if (replaced != NULL)
                FreeVec(replaced);
        }
    }
    AvibeFileFree(contents);
}

/* Ordner durchlaufen und passende Dateien bearbeiten. */
static void AvibeWalkFolder(struct AvibeFindRun *run, CONST_STRPTR folder,
                            CONST_STRPTR parsedPattern, BOOL subdirs, LONG depth)
{
    APTR context;
    struct ExamineData *data;

    context = ObtainDirContextTags(EX_StringNameInput, folder,
                                   EX_DataFields, EXF_NAME | EXF_TYPE,
                                   TAG_DONE);
    if (context == NULL)
    {
        run->errors++;
        return;
    }

    while ((data = ExamineDir(context)) != NULL)
    {
        char full[AVIBE_FINDALL_PATHLEN];

        snprintf(full, sizeof(full), "%s", folder);
        if (!AddPart(full, data->Name, sizeof(full)))
            continue;

        if (run->projectMode && AvibeProjectSkipSearchName(data->Name))
            continue;

        if (EXD_IS_DIRECTORY(data))
        {
            if (subdirs && depth < AVIBE_FINDALL_MAXDEPTH)
                AvibeWalkFolder(run, full, parsedPattern, subdirs, depth + 1);
        }
        else if (EXD_IS_FILE(data) &&
                 MatchPatternNoCase(parsedPattern, data->Name))
        {
            AvibeProcessFile(run, full, data->Name);
            if (run->fa->truncated && !run->replaceMode)
                break;
        }
    }
    ReleaseDirContext(context);
}

/* ------------------------------------------------------------------------ */
/* Oberflaeche                                                              */
/* ------------------------------------------------------------------------ */

static BOOL AvibeFindAllChecked(Object *check)
{
    ULONG selected = FALSE;

    get(check, MUIA_Selected, &selected);
    return selected != FALSE;
}

static void AvibeFindAllString(Object *string, char *dest, ULONG size)
{
    ULONG contents = 0;

    GetAttr(MUIA_String_Contents, string, &contents);
    snprintf(dest, size, "%s", contents != 0 ? (const char *)contents : "");
}

BOOL AvibeFindAllInit(struct AvibeFindAll *fa)
{
    memset(fa, 0, sizeof(*fa));
    fa->hits = (struct AvibeFindHit *)AllocVecTags(
        sizeof(struct AvibeFindHit) * AVIBE_FINDALL_MAXHITS,
        AVT_Type, MEMF_PRIVATE, TAG_DONE);
    snprintf(fa->summary, sizeof(fa->summary),
             "Noch keine Suche in mehreren Dateien");
    return fa->hits != NULL;
}

Object *AvibeFindAllCreateResults(struct AvibeFindAll *fa)
{
    Object *list;
    Object *view;
    Object *summary;
    Object *layout;

    summary = TextObject,
        MUIA_Text_Contents, fa->summary,
        MUIA_Weight, 0,
    End;

    view = NListviewObject,
        MUIA_NListview_NList, list = NListObject,
            MUIA_NList_Format, "",
            MUIA_NList_Title, FALSE,
        End,
        MUIA_Weight, 100,
    End;

    if (summary == NULL || view == NULL || list == NULL)
    {
        if (summary != NULL)
            MUI_DisposeObject(summary);
        if (view != NULL)
            MUI_DisposeObject(view);
        return NULL;
    }

    layout = VGroup,
        Child, summary,
        Child, view,
    End;
    if (layout == NULL)
    {
        MUI_DisposeObject(summary);
        MUI_DisposeObject(view);
        return NULL;
    }

    fa->resultList = list;
    fa->summaryText = summary;
    return layout;
}

Object *AvibeFindAllCreateWindow(struct AvibeFindAll *fa)
{
    static STRPTR modes[] =
    {
        "Normal",
        "Regulaerer Ausdruck",
        "DOS-Muster (nur Suchen)",
        NULL
    };
    static STRPTR scopes[] =
    {
        "Aktuelles Dokument",
        "Offene Dokumente",
        "Dateien auf Platte",
        "Projektordner",
        NULL
    };
    Object *findString;
    Object *replaceString;
    Object *scopeRadio;
    Object *folderString;
    Object *patternString;
    Object *caseCheck;
    Object *subdirCheck;
    Object *modeRadio;
    Object *backupCheck;
    Object *searchButton;
    Object *replaceButton;
    Object *closeButton;
    Object *window;

    window = WindowObject,
        MUIA_Window_Title, "Suchen und Ersetzen",
        MUIA_Window_Width, 520,
        WindowContents, VGroup,
            Child, ColGroup(2),
                Child, Label("Suchen nach:"),
                Child, findString = StringObject,
                    StringFrame,
                    MUIA_String_MaxLen, AVIBE_FINDALL_NEEDLEMAX,
                    MUIA_CycleChain, TRUE,
                End,
                Child, Label("Ersetzen durch:"),
                Child, replaceString = StringObject,
                    StringFrame,
                    MUIA_String_MaxLen, 256,
                    MUIA_CycleChain, TRUE,
                End,
                Child, Label("Bereich:"),
                Child, scopeRadio = RadioObject,
                    MUIA_Radio_Entries, scopes,
                    MUIA_Radio_Active, 0,
                    MUIA_CycleChain, TRUE,
                End,
                Child, Label("Ordner:"),
                Child, PopaslObject,
                    MUIA_Popasl_Type, ASL_FileRequest,
                    ASLFR_DrawersOnly, TRUE,
                    ASLFR_TitleText, "Ordner waehlen",
                    MUIA_Popstring_String, folderString = StringObject,
                        StringFrame,
                        MUIA_String_MaxLen, AVIBE_FINDALL_PATHLEN,
                        MUIA_CycleChain, TRUE,
                    End,
                    MUIA_Popstring_Button, PopButton(MUII_PopDrawer),
                End,
                Child, Label("Dateimuster:"),
                Child, patternString = StringObject,
                    StringFrame,
                    MUIA_String_Contents, "#?.(c|h|md|txt)",
                    MUIA_String_MaxLen, 256,
                    MUIA_CycleChain, TRUE,
                End,
            End,
            Child, HGroup,
                Child, caseCheck = CheckMark(FALSE),
                Child, Label("Gross-/Kleinschreibung beachten"),
            End,
            Child, HGroup,
                Child, subdirCheck = CheckMark(TRUE),
                Child, Label("Unterordner einschliessen"),
            End,
            Child, VGroup,
                GroupFrameT("Suchmodus"),
                Child, modeRadio = RadioObject,
                    MUIA_Radio_Entries, modes,
                    MUIA_Radio_Active, 0,
                    MUIA_CycleChain, TRUE,
                End,
            End,
            Child, HGroup,
                Child, backupCheck = CheckMark(TRUE),
                Child, Label("Beim Ersetzen auf Platte Sicherung (.bak) anlegen"),
            End,
            Child, HGroup,
                Child, searchButton = SimpleButton("Alle suchen"),
                Child, replaceButton = SimpleButton("Alle ersetzen"),
                Child, closeButton = SimpleButton("Schliessen"),
            End,
        End,
    End;

    if (window == NULL || findString == NULL || replaceString == NULL ||
        scopeRadio == NULL || folderString == NULL || patternString == NULL ||
        caseCheck == NULL || subdirCheck == NULL || modeRadio == NULL ||
        backupCheck == NULL || searchButton == NULL || replaceButton == NULL ||
        closeButton == NULL)
    {
        if (window != NULL)
            MUI_DisposeObject(window);
        return NULL;
    }

    fa->window = window;
    fa->findString = findString;
    fa->replaceString = replaceString;
    fa->scopeRadio = scopeRadio;
    fa->folderString = folderString;
    fa->patternString = patternString;
    fa->caseCheck = caseCheck;
    fa->subdirCheck = subdirCheck;
    fa->modeRadio = modeRadio;
    fa->backupCheck = backupCheck;

    /* Return im Suchfeld startet die Suche. */
    DoMethod(findString, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_FINDALL_SEARCH);
    DoMethod(searchButton, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Application,
             2, MUIM_Application_ReturnID, AVIBE_ID_FINDALL_SEARCH);
    DoMethod(replaceButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_FINDALL_REPLACE);
    DoMethod(closeButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_FINDALL_CLOSE);
    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_FINDALL_CLOSE);
    return window;
}

void AvibeFindAllAttach(struct AvibeFindAll *fa, Object *app)
{
    fa->app = app;
    if (fa->resultList != NULL)
        DoMethod(fa->resultList, MUIM_Notify, MUIA_NList_DoubleClick,
                 MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
                 AVIBE_ID_FINDALL_JUMP);
}

void AvibeFindAllSetProjectDir(struct AvibeFindAll *fa, CONST_STRPTR dir)
{
    snprintf(fa->projectDir, sizeof(fa->projectDir), "%s",
             dir != NULL ? dir : "");
}

void AvibeFindAllShowProject(struct AvibeFindAll *fa, struct AvibeWorkspace *ws)
{
    if (fa->window == NULL)
        return;
    if (fa->projectDir[0] == '\0')
    {
        AvibeUiShowMessage(fa->app, NULL, "Im Projekt suchen",
                           "Es ist kein Projekt geoeffnet.");
        return;
    }
    set(fa->scopeRadio, MUIA_Radio_Active, AVIBE_FINDALL_SCOPE_PROJECT);
    AvibeFindAllShow(fa, ws);
}

void AvibeFindAllShow(struct AvibeFindAll *fa, struct AvibeWorkspace *ws)
{
    ULONG folder = 0;
    struct AvibeDocument *doc;

    if (fa->window == NULL)
        return;

    GetAttr(MUIA_String_Contents, fa->folderString, &folder);
    doc = AvibeWorkspaceActiveDocument(ws);
    if ((folder == 0 || ((const char *)folder)[0] == '\0') && doc != NULL &&
        doc->path != NULL)
    {
        static char dir[AVIBE_FINDALL_PATHLEN];
        STRPTR end;

        snprintf(dir, sizeof(dir), "%s", doc->path);
        end = PathPart(dir);
        if (end != NULL)
            *end = '\0';
        set(fa->folderString, MUIA_String_Contents, dir);
    }

    set(fa->window, MUIA_Window_ActiveObject, fa->findString);
    set(fa->window, MUIA_Window_Open, TRUE);
    DoMethod(fa->window, MUIM_Window_ToFront);
}

/* Trefferliste und Zusammenfassung aus fa->hits neu aufbauen. */
static void AvibeFindAllShowHits(struct AvibeFindAll *fa,
                                 const struct AvibeFindRun *run)
{
    ULONG i;

    set(fa->resultList, MUIA_NList_Quiet, TRUE);
    DoMethod(fa->resultList, MUIM_NList_Clear);
    for (i = 0; i < fa->hitCount; i++)
        DoMethod(fa->resultList, MUIM_NList_InsertSingle, fa->hits[i].label,
                 MUIV_NList_Insert_Bottom);
    set(fa->resultList, MUIA_NList_Quiet, FALSE);

    snprintf(fa->summary, sizeof(fa->summary),
             "Suche \"%.40s\": %lu Treffer in %lu Dateien%s%s",
             run->needle, (unsigned long)run->matches,
             (unsigned long)run->files,
             fa->truncated ? " (Liste gekuerzt)" : "",
             run->skipped > 0 ? " (Binaer-/Grossdateien uebersprungen)" : "");
    set(fa->summaryText, MUIA_Text_Contents, fa->summary);

    /* Reiter "Ausgaben" nach vorn holen. */
    if (fa->bottomPages != NULL)
        set(fa->bottomPages, MUIA_Group_ActivePage, 1);
}

static void AvibeFindRunFree(struct AvibeFindRun *run)
{
    if (run->re != NULL)
        AvibeRegexFree(run->re);
    FreeVec(run);
}

/* Gemeinsame Vorbereitung; FALSE, wenn die Eingaben nicht reichen. */
static BOOL AvibeFindAllPrepare(struct AvibeFindAll *fa, struct AvibeFindRun *run,
                                struct AvibeWorkspace *ws, BOOL replaceMode,
                                ULONG *scope, char *folder, ULONG folderSize)
{
    char pattern[256];
    char findText[AVIBE_FINDALL_NEEDLEMAX];
    char message[160];

    memset(run, 0, sizeof(*run));
    run->fa = fa;
    run->ws = ws;

    AvibeFindAllString(fa->findString, findText, sizeof(findText));
    snprintf(run->needle, sizeof(run->needle), "%s", findText);
    run->nlen = (ULONG)strlen(run->needle);
    if (run->nlen == 0)
    {
        AvibeUiShowMessage(fa->app, fa->window, "Suchen in Dateien",
                           "Bitte einen Suchtext eingeben.");
        return FALSE;
    }

    run->caseSensitive = AvibeFindAllChecked(fa->caseCheck);
    {
        ULONG mode = 0;

        GetAttr(MUIA_Radio_Active, fa->modeRadio, &mode);
        run->regexMode = mode == 1;
        run->dosMode = mode == 2;
    }
    run->backup = AvibeFindAllChecked(fa->backupCheck);
    run->replaceMode = FALSE;

    if (replaceMode && run->dosMode)
    {
        AvibeUiShowMessage(fa->app, fa->window, "Alle ersetzen",
                           "Ersetzen funktioniert nur mit normalem Suchtext, "
                           "nicht mit DOS-Muster.");
        return FALSE;
    }

    if (run->regexMode)
    {
        char error[80];

        run->re = AvibeRegexCompile(run->needle, !run->caseSensitive, error,
                                    sizeof(error));
        if (run->re == NULL)
        {
            snprintf(message, sizeof(message),
                     "Regulaerer Ausdruck ungueltig: %s", error);
            AvibeUiShowMessage(fa->app, fa->window, "Suchen und Ersetzen",
                               message);
            return FALSE;
        }
    }

    if (run->dosMode)
    {
        char wrapped[2 * AVIBE_FINDALL_NEEDLEMAX];

        snprintf(wrapped, sizeof(wrapped), "#?%s#?", run->needle);
        if (ParsePatternNoCase(wrapped, run->dosPattern,
                               sizeof(run->dosPattern)) < 0 ||
            (run->caseSensitive &&
             ParsePattern(wrapped, run->dosPattern,
                          sizeof(run->dosPattern)) < 0))
        {
            snprintf(message, sizeof(message),
                     "Das DOS-Muster \"%.60s\" ist ungueltig.", run->needle);
            AvibeUiShowMessage(fa->app, fa->window, "Suchen in Dateien", message);
            return FALSE;
        }
    }

    AvibeFindAllString(fa->replaceString, run->replacement,
                       sizeof(run->replacement));
    run->rlen = (ULONG)strlen(run->replacement);

    *scope = 0;
    GetAttr(MUIA_Radio_Active, fa->scopeRadio, scope);

    folder[0] = '\0';
    if (*scope == AVIBE_FINDALL_SCOPE_PROJECT)
    {
        run->projectMode = TRUE;
        snprintf(folder, folderSize, "%s", fa->projectDir);
    }
    if (*scope == 2 || *scope == AVIBE_FINDALL_SCOPE_PROJECT)
    {
        if (*scope == 2)
            AvibeFindAllString(fa->folderString, folder, folderSize);
        if (folder[0] == '\0')
        {
            AvibeUiShowMessage(fa->app, fa->window, "Suchen in Dateien",
                               *scope == AVIBE_FINDALL_SCOPE_PROJECT
                                   ? "Es ist kein Projekt geoeffnet."
                                   : "Bitte einen Ordner angeben.");
            return FALSE;
        }
        AvibeFindAllString(fa->patternString, pattern, sizeof(pattern));
        if (pattern[0] == '\0')
            snprintf(pattern, sizeof(pattern), "#?");
        if (ParsePatternNoCase(pattern, run->filePattern,
                               sizeof(run->filePattern)) < 0)
        {
            AvibeUiShowMessage(fa->app, fa->window, "Suchen in Dateien",
                               "Das Dateimuster ist ungueltig.");
            return FALSE;
        }
    }
    return TRUE;
}

/* Durchlauf ueber den gewaehlten Bereich. */
static void AvibeFindAllRun(struct AvibeFindRun *run, ULONG scope,
                            CONST_STRPTR folder, BOOL subdirs)
{
    if (scope == 0)
    {
        struct AvibeDocument *doc = AvibeWorkspaceActiveDocument(run->ws);

        if (doc != NULL)
            AvibeProcessOpenDocument(run, doc);
    }
    else if (scope == 1)
    {
        ULONG i;

        for (i = 0; i < run->ws->count; i++)
            AvibeProcessOpenDocument(run, run->ws->docs[i]);
    }
    else
        AvibeWalkFolder(run, folder, run->filePattern,
                        subdirs || scope == AVIBE_FINDALL_SCOPE_PROJECT, 0);
}

static void AvibeFindAllSearch(struct AvibeFindAll *fa, struct AvibeWorkspace *ws)
{
    struct AvibeFindRun *run;
    char folder[AVIBE_FINDALL_PATHLEN];
    ULONG scope = 0;

    run = (struct AvibeFindRun *)AllocVecTags(sizeof(*run), AVT_Type,
                                              MEMF_PRIVATE, TAG_DONE);
    if (run == NULL)
        return;

    if (AvibeFindAllPrepare(fa, run, ws, FALSE, &scope, folder, sizeof(folder)))
    {
        set(fa->app, MUIA_Application_Sleep, TRUE);
        fa->hitCount = 0;
        fa->truncated = FALSE;
        AvibeFindAllRun(run, scope, folder, AvibeFindAllChecked(fa->subdirCheck));
        AvibeFindAllShowHits(fa, run);
        set(fa->app, MUIA_Application_Sleep, FALSE);

        if (run->regexLimit)
            AvibeUiShowMessage(fa->app, fa->window, "Suchen und Ersetzen",
                               "Der Ausdruck ist fuer diesen Text zu "
                               "aufwendig; die Suche wurde abgebrochen.");
        else if (run->matches == 0)
            AvibeUiShowMessage(fa->app, fa->window, "Suchen in Dateien",
                               "Der Suchtext wurde nicht gefunden.");
    }
    AvibeFindRunFree(run);
}

static void AvibeFindAllReplace(struct AvibeFindAll *fa,
                                struct AvibeWorkspace *ws)
{
    struct AvibeFindRun *run;
    char folder[AVIBE_FINDALL_PATHLEN];
    ULONG scope = 0;
    BOOL subdirs;

    run = (struct AvibeFindRun *)AllocVecTags(sizeof(*run), AVT_Type,
                                              MEMF_PRIVATE, TAG_DONE);
    if (run == NULL)
        return;

    if (!AvibeFindAllPrepare(fa, run, ws, TRUE, &scope, folder, sizeof(folder)))
    {
        AvibeFindRunFree(run);
        return;
    }
    subdirs = AvibeFindAllChecked(fa->subdirCheck);

    /* 1. Durchlauf: zaehlen und die Trefferliste zeigen. */
    set(fa->app, MUIA_Application_Sleep, TRUE);
    fa->hitCount = 0;
    fa->truncated = FALSE;
    AvibeFindAllRun(run, scope, folder, subdirs);
    AvibeFindAllShowHits(fa, run);
    set(fa->app, MUIA_Application_Sleep, FALSE);

    if (run->regexLimit || run->matches == 0)
    {
        AvibeUiShowMessage(fa->app, fa->window, "Alle ersetzen",
                           run->regexLimit
                               ? "Der Ausdruck ist fuer diesen Text zu "
                                 "aufwendig; es wurde nichts ersetzt."
                               : "Der Suchtext wurde nicht gefunden.");
        AvibeFindRunFree(run);
        return;
    }

    if (MUI_Request(fa->app, fa->window, 0, "Alle ersetzen",
                    "_Ersetzen|*_Abbrechen",
                    "%lu Treffer in %lu %s durch \"%s\" ersetzen?%s",
                    (unsigned long)run->matches, (unsigned long)run->files,
                    scope < 2 ? "Dokumenten" : "Dateien", run->replacement,
                    scope >= 2 && run->backup
                        ? "\nVon Dateien auf Platte wird eine .bak-Kopie angelegt."
                        : "\nDie Aenderungen lassen sich in den Dokumenten "
                          "rueckgaengig machen.") != 1)
    {
        AvibeFindRunFree(run);
        return;
    }

    /* 2. Durchlauf: ersetzen. */
    {
        struct AvibeDocument *original = AvibeWorkspaceActiveDocument(ws);
        ULONG expectedMatches = run->matches;
        char message[240];

        run->matches = 0;
        run->files = 0;
        run->replaceMode = TRUE;
        set(fa->app, MUIA_Application_Sleep, TRUE);
        AvibeFindAllRun(run, scope, folder, subdirs);
        if (original != NULL)
            AvibeWorkspaceActivateDocument(ws, original);
        set(fa->app, MUIA_Application_Sleep, FALSE);

        snprintf(message, sizeof(message),
                 "%lu von %lu Treffern in %lu Dateien ersetzt.%s",
                 (unsigned long)run->replaced, (unsigned long)expectedMatches,
                 (unsigned long)run->replacedFiles,
                 run->errors > 0 ? "\nEs gab Fehler: Pruefen Sie die Trefferliste "
                                   "und die betroffenen Dateien."
                                 : "");
        AvibeUiShowMessage(fa->app, fa->window, "Alle ersetzen", message);
    }
    AvibeFindRunFree(run);
}

static void AvibeFindAllJump(struct AvibeFindAll *fa, struct AvibeWorkspace *ws)
{
    ULONG active = 0;
    struct AvibeFindHit *hit;
    struct AvibeDocument *doc = NULL;
    ULONG i;

    GetAttr(MUIA_NList_Active, fa->resultList, &active);
    if ((LONG)active < 0 || active >= fa->hitCount)
        return;
    hit = &fa->hits[active];

    if (hit->slot >= 0)
    {
        for (i = 0; i < ws->count; i++)
        {
            if (ws->docs[i]->slot == hit->slot)
                doc = ws->docs[i];
        }
    }
    if (doc == NULL && hit->path[0] != '\0')
    {
        if (AvibeWorkspaceOpenPath(ws, hit->path, FALSE))
            doc = AvibeWorkspaceActiveDocument(ws);
    }
    if (doc == NULL)
    {
        AvibeUiShowMessage(fa->app, NULL, "Suchen in Dateien",
                           "Das Dokument ist nicht mehr offen.");
        return;
    }

    AvibeWorkspaceActivateDocument(ws, doc);
    set(doc->editor, MUIA_TextEditor_CursorY, (ULONG)(hit->line - 1));
    set(doc->editor, MUIA_TextEditor_CursorX, (ULONG)(hit->col - 1));
}

BOOL AvibeFindAllHandle(struct AvibeFindAll *fa, struct AvibeWorkspace *ws,
                        LONG returnID)
{
    switch (returnID)
    {
        case AVIBE_ID_FINDALL_SEARCH:
            AvibeFindAllSearch(fa, ws);
            return TRUE;
        case AVIBE_ID_FINDALL_REPLACE:
            AvibeFindAllReplace(fa, ws);
            return TRUE;
        case AVIBE_ID_FINDALL_CLOSE:
            set(fa->window, MUIA_Window_Open, FALSE);
            return TRUE;
        case AVIBE_ID_FINDALL_JUMP:
            AvibeFindAllJump(fa, ws);
            return TRUE;
    }
    return FALSE;
}

void AvibeFindAllFree(struct AvibeFindAll *fa)
{
    if (fa->hits != NULL)
    {
        FreeVec(fa->hits);
        fa->hits = NULL;
    }
    fa->hitCount = 0;
}
