#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <exec/memory.h>
#include <exec/exectags.h>
#include <exec/semaphores.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <dos/dosextens.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <devices/inputevent.h>
#include <libraries/mui.h>
#include <mui/TextEditor_mcc.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <stdio.h>
#include <string.h>
#include <strings.h>

#include <SDI_hook.h>

#include "avibe_shell.h"
#include "avibe_prefs.h"
#include "avibe_log.h"
#include "../editor_mcc/include/mui/AvibeEditor_mcc.h"

/* Gemeinsamer Puffer zwischen Lese-Hilfsprozess und Hauptprogramm. */
#define AVIBE_SHELL_BUFSIZE   32768UL
#define AVIBE_SHELL_MAXLINES  5000UL

/* Eigenes Attribut der Eingabeklasse: Zeiger auf die Shell (nur bei OM_NEW). */
#define AVIBE_SHELLA_Owner (TAG_USER | 0x00A1B101UL)

/* Rohe Tastencodes (Pfeil hoch/runter, C). */
#define AVIBE_RAWKEY_UP    0x4C
#define AVIBE_RAWKEY_DOWN  0x4D
#define AVIBE_RAWKEY_C     0x33

/*
 * Ein Befehlslauf. Die Struktur gehoert dem Hauptprogramm, wird aber vom
 * Hilfsprozess mitbenutzt; Zugriffe auf buf/used/Flags laufen ueber sem.
 * Ist der Befehl beim Beenden der Anwendung noch aktiv, wird der Lauf
 * abgekoppelt (detached) und der Hilfsprozess gibt ihn selbst frei.
 */
struct AvibeShellJob
{
    struct SignalSemaphore sem;
    struct Task *owner;           /* Hauptaufgabe, bekommt das Signal */
    ULONG sigMask;
    char command[AVIBE_SHELL_CMDLEN];
    char dir[AVIBE_SHELL_PATHLEN];
    char pipe[64];                /* Name der PIPE: */
    char childName[48];           /* Prozessname des Befehls (fuer Ctrl-C) */
    char script[64];              /* Hilfsskript mit Path-Zeile (leer = keins) */
    ULONG used;                   /* belegte Bytes in buf */
    BOOL finished;
    BOOL failed;                  /* Pipe oder Befehl liess sich nicht starten */
    BOOL aborted;
    BOOL detached;
    UBYTE buf[AVIBE_SHELL_BUFSIZE];
    UBYTE out[AVIBE_SHELL_BUFSIZE + 4]; /* gefilterter Text fuer die Anzeige */
};

/* Uebergabe des Auftrags an den neuen Hilfsprozess (immer nur ein Lauf). */
static struct AvibeShellJob *gStartJob = NULL;

/* ------------------------------------------------------------------------ */
/* Lese-Hilfsprozess                                                        */
/* ------------------------------------------------------------------------ */

/* Daten an das Hauptprogramm uebergeben; wartet, wenn der Puffer voll ist. */
static void AvibeShellPush(struct AvibeShellJob *job, const UBYTE *data, LONG n)
{
    for (;;)
    {
        ObtainSemaphore(&job->sem);
        if (job->detached)
        {
            ReleaseSemaphore(&job->sem);
            return;
        }
        if (job->used + (ULONG)n <= AVIBE_SHELL_BUFSIZE)
        {
            CopyMem((APTR)data, job->buf + job->used, (ULONG)n);
            job->used += (ULONG)n;
            ReleaseSemaphore(&job->sem);
            Signal(job->owner, job->sigMask);
            return;
        }
        ReleaseSemaphore(&job->sem);
        Signal(job->owner, job->sigMask);
        Delay(5);
    }
}

/*
 * Prozess pro Befehl: legt die Pipe an, startet den Befehl asynchron mit der
 * Pipe als Ausgabe und liest, bis die Pipe geschlossen wird (Befehl fertig).
 * Hier wird bewusst keine C-Bibliothek benutzt.
 */
static LONG AvibeShellWorker(STRPTR args, LONG length, APTR sysbase)
{
    struct AvibeShellJob *job = gStartJob;
    struct Task *owner;
    ULONG mask;
    BPTR wr = 0, rd = 0, nil = 0, lock = 0, oldDir = 0;
    BOOL started = FALSE;
    BOOL failed = FALSE;
    UBYTE chunk[2048];

    (void)args;
    (void)length;
    (void)sysbase;

    if (job == NULL)
        return 20;
    gStartJob = NULL;
    owner = job->owner;
    mask = job->sigMask;

    wr = Open(job->pipe, MODE_NEWFILE);
    if (wr != 0)
        rd = Open(job->pipe, MODE_OLDFILE);
    nil = Open("NIL:", MODE_OLDFILE);

    if (wr != 0 && rd != 0 && nil != 0)
    {
        LONG rc;

        if (job->dir[0] != 0)
            lock = Lock(job->dir, SHARED_LOCK);
        if (lock != 0)
            oldDir = SetCurrentDir(lock);

        rc = SystemTags(job->command,
                        SYS_Input, nil,
                        SYS_Output, wr,
                        SYS_Asynch, TRUE,
                        NP_Name, job->childName,
                        /* Fehlermeldungen (gcc, ld) in dieselbe Pipe; die
                           Ausgabe schliesst das System, nicht der Fehlerkanal. */
                        SYS_Error, wr,
                        SYS_CloseError, FALSE,
                        TAG_DONE);

        if (lock != 0)
            SetCurrentDir(oldDir);

        if (rc == -1)
        {
            /* Nicht gestartet: die Handles gehoeren noch uns. */
            Close(wr);
            Close(nil);
            failed = TRUE;
        }
        else
            started = TRUE;
        /* Bei Erfolg schliesst das System wr und nil nach dem Befehl. */
        wr = 0;
        nil = 0;
    }
    else
        failed = TRUE;

    if (wr != 0)
        Close(wr);
    if (nil != 0)
        Close(nil);

    if (started)
    {
        for (;;)
        {
            LONG n = Read(rd, chunk, sizeof(chunk));

            if (n <= 0)
                break;
            AvibeShellPush(job, chunk, n);
        }
    }

    if (rd != 0)
        Close(rd);
    if (lock != 0)
        UnLock(lock);
    if (job->script[0] != 0)
        Delete(job->script);

    ObtainSemaphore(&job->sem);
    if (job->detached)
    {
        ReleaseSemaphore(&job->sem);
        FreeVec(job);
        return 0;
    }
    job->failed = failed;
    job->finished = TRUE;
    ReleaseSemaphore(&job->sem);

    /* job gehoert ab hier dem Hauptprogramm. */
    Signal(owner, mask);
    return 0;
}

/* ------------------------------------------------------------------------ */
/* Eingabezeile mit Verlauf (Unterklasse von String.mui)                    */
/* ------------------------------------------------------------------------ */

struct AvibeShellInputData
{
    struct AvibeShell *shell;
    struct MUI_EventHandlerNode ehn;
    BOOL handlerAdded;
};

static void AvibeShellHistoryStep(struct AvibeShell *shell, LONG direction)
{
    LONG pos;

    if (shell->historyCount == 0)
        return;

    pos = shell->historyPos + direction;
    if (pos < 0)
        pos = 0;
    if (pos > shell->historyCount)
        pos = shell->historyCount;
    shell->historyPos = pos;

    set(shell->input, MUIA_String_Contents,
        pos == shell->historyCount ? (STRPTR)"" : shell->history[pos]);
}

DISPATCHER(AvibeShellInputDispatcher)
{
    struct AvibeShellInputData *data;

    switch (msg->MethodID)
    {
        case OM_NEW:
        {
            IPTR result = IDoSuperMethodA(cl, obj, msg);

            if (result != 0)
            {
                struct opSet *ops = (struct opSet *)msg;
                struct TagItem *tag = ops->ops_AttrList;

                data = INST_DATA(cl, (Object *)result);
                data->shell = NULL;
                data->handlerAdded = FALSE;
                while (tag != NULL && tag->ti_Tag != TAG_DONE)
                {
                    if (tag->ti_Tag == AVIBE_SHELLA_Owner)
                        data->shell = (struct AvibeShell *)tag->ti_Data;
                    tag++;
                }
            }
            return result;
        }

        case MUIM_Setup:
        {
            if (!IDoSuperMethodA(cl, obj, msg))
                return FALSE;

            data = INST_DATA(cl, obj);
            data->ehn.ehn_Priority = 1;
            data->ehn.ehn_Flags = 0;
            data->ehn.ehn_Object = obj;
            data->ehn.ehn_Class = cl;
            data->ehn.ehn_Events = IDCMP_RAWKEY;
            DoMethod(_win(obj), MUIM_Window_AddEventHandler, &data->ehn);
            data->handlerAdded = TRUE;
            return TRUE;
        }

        case MUIM_Cleanup:
        {
            data = INST_DATA(cl, obj);
            if (data->handlerAdded)
            {
                DoMethod(_win(obj), MUIM_Window_RemEventHandler, &data->ehn);
                data->handlerAdded = FALSE;
            }
            return IDoSuperMethodA(cl, obj, msg);
        }

        case MUIM_HandleEvent:
        {
            struct MUIP_HandleEvent *he = (struct MUIP_HandleEvent *)msg;

            data = INST_DATA(cl, obj);
            if (data->shell != NULL && he->imsg != NULL &&
                he->imsg->Class == IDCMP_RAWKEY)
            {
                ULONG active = 0;

                GetAttr(MUIA_Window_ActiveObject, _win(obj), &active);
                if ((Object *)active == obj)
                {
                    UWORD code = he->imsg->Code;
                    UWORD key = code & ~IECODE_UP_PREFIX;
                    BOOL release = (code & IECODE_UP_PREFIX) != 0;

                    if (key == AVIBE_RAWKEY_UP || key == AVIBE_RAWKEY_DOWN)
                    {
                        if (!release)
                            AvibeShellHistoryStep(data->shell,
                                                  key == AVIBE_RAWKEY_UP ? -1 : 1);
                        return MUI_EventHandlerRC_Eat;
                    }
                    if (key == AVIBE_RAWKEY_C &&
                        (he->imsg->Qualifier & IEQUALIFIER_CONTROL) != 0)
                    {
                        if (!release)
                            AvibeShellAbort(data->shell);
                        return MUI_EventHandlerRC_Eat;
                    }
                }
            }
            return IDoSuperMethodA(cl, obj, msg);
        }
    }

    return IDoSuperMethodA(cl, obj, msg);
}

/* ------------------------------------------------------------------------ */
/* Anzeige                                                                  */
/* ------------------------------------------------------------------------ */

/* Text unveraendert an das Ende der Ausgabe haengen. */
static void AvibeShellPrint(struct AvibeShell *shell, const char *text)
{
    size_t length = strlen(text);
    size_t i;

    if (length == 0 || shell->output == NULL)
        return;

    DoMethod(shell->output, MUIM_TextEditor_InsertText, (STRPTR)text,
             MUIV_TextEditor_InsertText_Bottom);

    for (i = 0; i < length; i++)
        if (text[i] == '\n')
            shell->lines++;
    shell->atLineStart = text[length - 1] == '\n';

    if (shell->lines > AVIBE_SHELL_MAXLINES)
    {
        /* Aeltere Ausgabe verwerfen, damit der Speicher nicht waechst. */
        set(shell->output, MUIA_TextEditor_Contents, "");
        shell->lines = 0;
        DoMethod(shell->output, MUIM_TextEditor_InsertText,
                 (STRPTR)"[aeltere Ausgabe verworfen]\n",
                 MUIV_TextEditor_InsertText_Bottom);
        shell->atLineStart = TRUE;
    }
}

/* Beginnt die naechste Ausgabe mitten in einer Zeile, erst umbrechen. */
static void AvibeShellLineStart(struct AvibeShell *shell)
{
    if (!shell->atLineStart)
        AvibeShellPrint(shell, "\n");
}

/*
 * Steuerzeichen und Escape-Folgen (Farben, Cursor) aus der Befehlsausgabe
 * entfernen: der Ausgabebereich ist kein Terminal. Zeilenumbruch und Tabulator
 * bleiben. Der Zustand merkt sich Folgen, die ueber Blockgrenzen reichen.
 * 0 = normal, 1 = nach ESC, 2 = in einer CSI-Folge.
 */
static ULONG AvibeShellFilter(struct AvibeShell *shell, const UBYTE *in,
                              ULONG count, UBYTE *out)
{
    ULONG i;
    ULONG n = 0;

    for (i = 0; i < count; i++)
    {
        UBYTE c = in[i];

        switch (shell->escState)
        {
            case 1:
                shell->escState = (c == '[') ? 2 : 0;
                continue;
            case 2:
                if (c >= 0x40 && c <= 0x7E)
                    shell->escState = 0;
                continue;
        }

        if (c == 0x1B)
            shell->escState = 1;
        else if (c == 0x9B)
            shell->escState = 2;
        else if (c == '\n' || c == '\t' || c >= 0x20)
        {
            if (c != 0x7F)
                out[n++] = c;
        }
    }
    out[n] = 0;
    return n;
}

static void AvibeShellUpdateCwd(struct AvibeShell *shell)
{
    if (shell->cwdText == NULL)
        return;

    snprintf(shell->cwdLabel, sizeof(shell->cwdLabel), "Ordner: %s",
             shell->cwd[0] != 0 ? shell->cwd : "(Standard)");
    set(shell->cwdText, MUIA_Text_Contents, shell->cwdLabel);
}

static void AvibeShellFreeJob(struct AvibeShell *shell)
{
    if (shell->job != NULL)
    {
        FreeVec(shell->job);
        shell->job = NULL;
    }
}

/* ------------------------------------------------------------------------ */
/* Oeffentliche Funktionen                                                  */
/* ------------------------------------------------------------------------ */

BOOL AvibeShellInit(struct AvibeShell *shell)
{
    memset(shell, 0, sizeof(*shell));
    shell->sigBit = -1;
    shell->atLineStart = TRUE;

    shell->mainTask = FindTask(NULL);
    shell->sigBit = AllocSignal(-1);
    if (shell->sigBit < 0)
        return FALSE;

    shell->inputClass = MUI_CreateCustomClass(
        NULL, MUIC_String, NULL, sizeof(struct AvibeShellInputData),
        ENTRY(AvibeShellInputDispatcher));
    if (shell->inputClass == NULL)
    {
        FreeSignal(shell->sigBit);
        shell->sigBit = -1;
        return FALSE;
    }

    shell->ready = TRUE;
    return TRUE;
}

Object *AvibeShellCreateLayout(struct AvibeShell *shell)
{
    Object *slider;
    Object *output;
    Object *input;
    Object *cwdText;
    Object *stopButton;
    Object *clearButton;
    Object *layout;

    if (shell->inputClass == NULL)
        return NULL;

    slider = ScrollbarObject,
        MUIA_Prop_Horiz, FALSE,
        MUIA_HorizWeight, 0,
        MUIA_VertWeight, 100,
    End;

    /* AvibeEditor.mcc statt TextEditor.mcc: so wird nur eine Klasse benoetigt. */
    output = MUI_NewObject(MUIC_AvibeEditor,
        /* Begruessung als Startinhalt: vor dem Oeffnen des Fensters darf der
           Editor noch nicht per Methode beschrieben werden. */
        MUIA_TextEditor_Contents,
        "Avibe Shell - Befehl eingeben und Return druecken.\n"
        "Pfeil hoch/runter: Verlauf, Ctrl-C: Abbrechen, cd, cls.\n",
        MUIA_TextEditor_ReadOnly, TRUE,
        MUIA_AvibeEditor_Folding, FALSE,
        MUIA_AvibeEditor_LineNumbers, FALSE,
        MUIA_AvibeEditor_ShowWhitespace, FALSE,
        MUIA_AvibeEditor_Settings, (ULONG)AvibePrefsShellSettings(),
        MUIA_TextEditor_FixedFont, TRUE,
        MUIA_TextEditor_ImportHook, MUIV_TextEditor_ImportHook_Plain,
        MUIA_TextEditor_WrapMode, MUIV_TextEditor_WrapMode_NoWrap,
        MUIA_TextEditor_UndoLevels, 1,
        MUIA_TextEditor_Slider, slider,
        MUIA_Weight, 100,
        TAG_DONE);

    input = NewObject(shell->inputClass->mcc_Class, NULL,
        StringFrame,
        MUIA_String_Contents, "",
        MUIA_String_MaxLen, AVIBE_SHELL_CMDLEN,
        MUIA_CycleChain, TRUE,
        AVIBE_SHELLA_Owner, (IPTR)shell,
        TAG_DONE);

    cwdText = TextObject,
        MUIA_Text_Contents, "Ordner: (Standard)",
        MUIA_Weight, 0,
    End;

    stopButton = SimpleButton("Abbrechen");
    clearButton = SimpleButton("Leeren");

    if (slider == NULL || output == NULL || input == NULL || cwdText == NULL ||
        stopButton == NULL || clearButton == NULL)
    {
        if (slider != NULL && output == NULL)
            MUI_DisposeObject(slider);
        if (output != NULL)
            MUI_DisposeObject(output);
        if (input != NULL)
            MUI_DisposeObject(input);
        if (cwdText != NULL)
            MUI_DisposeObject(cwdText);
        if (stopButton != NULL)
            MUI_DisposeObject(stopButton);
        if (clearButton != NULL)
            MUI_DisposeObject(clearButton);
        return NULL;
    }

    layout = VGroup,
        Child, HGroup,
            MUIA_Group_Spacing, 0,
            Child, output,
            Child, slider,
        End,
        Child, cwdText,
        Child, HGroup,
            Child, input,
            Child, stopButton,
            Child, clearButton,
        End,
    End;

    if (layout == NULL)
    {
        MUI_DisposeObject(output);
        MUI_DisposeObject(slider);
        MUI_DisposeObject(input);
        MUI_DisposeObject(cwdText);
        MUI_DisposeObject(stopButton);
        MUI_DisposeObject(clearButton);
        return NULL;
    }

    shell->output = output;
    shell->lines = 2;
    shell->atLineStart = TRUE;
    shell->input = input;
    shell->cwdText = cwdText;
    shell->stopButton = stopButton;
    shell->clearButton = clearButton;
    return layout;
}

void AvibeShellAttach(struct AvibeShell *shell, Object *app)
{
    shell->app = app;
    if (shell->input == NULL)
        return;

    DoMethod(shell->input, MUIM_Notify, MUIA_String_Acknowledge,
             MUIV_EveryTime, app, 2, MUIM_Application_ReturnID,
             AVIBE_ID_SHELL_RUN);
    DoMethod(shell->stopButton, MUIM_Notify, MUIA_Pressed, FALSE,
             app, 2, MUIM_Application_ReturnID, AVIBE_ID_SHELL_STOP);
    DoMethod(shell->clearButton, MUIM_Notify, MUIA_Pressed, FALSE,
             app, 2, MUIM_Application_ReturnID, AVIBE_ID_SHELL_CLEAR);
    set(shell->stopButton, MUIA_Disabled, TRUE);
}

ULONG AvibeShellSignalMask(const struct AvibeShell *shell)
{
    return (shell->ready && shell->sigBit >= 0) ? (1UL << shell->sigBit) : 0;
}

void AvibeShellPoll(struct AvibeShell *shell)
{
    struct AvibeShellJob *job = shell->job;
    ULONG n;
    BOOL finished;
    BOOL failed;
    BOOL aborted;

    if (job == NULL)
        return;

    ObtainSemaphore(&job->sem);
    n = job->used;
    if (n > 0)
    {
        CopyMem(job->buf, job->out, n);
        job->used = 0;
    }
    finished = job->finished;
    failed = job->failed;
    aborted = job->aborted;
    ReleaseSemaphore(&job->sem);

    if (n > 0)
    {
        /* In-place-Filterung: es wird nie schneller geschrieben als gelesen. */
        ULONG filtered = AvibeShellFilter(shell, job->out, n, job->out);

        if (filtered > 0)
            AvibeShellPrint(shell, (const char *)job->out);
    }

    if (finished)
    {
        AvibeShellLineStart(shell);
        if (failed)
            AvibeShellPrint(shell, "[Befehl konnte nicht gestartet werden "
                                   "(PIPE: verfuegbar?)]\n");
        else if (aborted)
            AvibeShellPrint(shell, "[abgebrochen]\n");
        else
            AvibeShellPrint(shell, "[beendet]\n");
        AvibeShellFreeJob(shell);
        set(shell->stopButton, MUIA_Disabled, TRUE);
    }
}

/* Ordner wechseln; Rueckgabe FALSE, wenn es ihn nicht gibt. */
static BOOL AvibeShellChangeDir(struct AvibeShell *shell, const char *arg)
{
    BPTR base = 0;
    BPTR oldDir = 0;
    BPTR target;
    BOOL ok = FALSE;
    struct ExamineData *dat;

    if (shell->cwd[0] != 0)
        base = Lock(shell->cwd, SHARED_LOCK);
    if (base != 0)
        oldDir = SetCurrentDir(base);
    target = Lock(arg, SHARED_LOCK);
    if (base != 0)
    {
        SetCurrentDir(oldDir);
        UnLock(base);
    }
    if (target == 0)
        return FALSE;

    dat = ExamineObjectTags(EX_FileLockInput, target, TAG_DONE);
    if (dat != NULL)
    {
        if (EXD_IS_DIRECTORY(dat))
            ok = NameFromLock(target, shell->cwd, sizeof(shell->cwd)) != 0;
        FreeDosObject(DOS_EXAMINEDATA, dat);
    }
    UnLock(target);
    return ok;
}

static BOOL AvibeShellIsWord(const char *text, const char *word)
{
    size_t length = strlen(word);

    return strncasecmp(text, word, length) == 0 &&
           (text[length] == 0 || text[length] == ' ' || text[length] == '\t');
}

static void AvibeShellAddHistory(struct AvibeShell *shell, const char *command)
{
    STRPTR copy;
    size_t length = strlen(command) + 1;

    if (shell->historyCount > 0 &&
        strcmp(shell->history[shell->historyCount - 1], command) == 0)
    {
        shell->historyPos = shell->historyCount;
        return;
    }

    copy = (STRPTR)AllocVecTags(length, AVT_Type, MEMF_PRIVATE, TAG_DONE);
    if (copy == NULL)
        return;
    memcpy(copy, command, length);

    if (shell->historyCount == AVIBE_SHELL_HISTORY)
    {
        FreeVec(shell->history[0]);
        memmove(&shell->history[0], &shell->history[1],
                sizeof(STRPTR) * (AVIBE_SHELL_HISTORY - 1));
        shell->historyCount--;
    }
    shell->history[shell->historyCount++] = copy;
    shell->historyPos = shell->historyCount;
}

void AvibeShellRun(struct AvibeShell *shell, CONST_STRPTR documentPath)
{
    ULONG contents = 0;
    char command[AVIBE_SHELL_CMDLEN];
    const char *text;
    struct AvibeShellJob *job;
    struct Process *proc;
    char prompt[AVIBE_SHELL_PATHLEN + AVIBE_SHELL_CMDLEN + 8];

    if (shell->input == NULL)
        return;

    if (shell->job != NULL)
    {
        AvibeShellLineStart(shell);
        AvibeShellPrint(shell, "[Es laeuft noch ein Befehl: warten oder "
                               "Abbrechen]\n");
        return;
    }

    GetAttr(MUIA_String_Contents, shell->input, &contents);
    if (contents == 0)
        return;
    strncpy(command, (const char *)contents, sizeof(command) - 1);
    command[sizeof(command) - 1] = 0;

    text = command;
    while (*text == ' ' || *text == '\t')
        text++;
    if (*text == 0)
        return;

    AvibeShellAddHistory(shell, text);
    set(shell->input, MUIA_String_Contents, "");

    /* Ohne "cd" gilt der Ordner des aktiven Dokuments. */
    if (!shell->cwdFixed && documentPath != NULL)
    {
        STRPTR end;

        strncpy(shell->cwd, (const char *)documentPath, sizeof(shell->cwd) - 1);
        shell->cwd[sizeof(shell->cwd) - 1] = 0;
        end = PathPart(shell->cwd);
        if (end != NULL)
            *end = 0;
    }
    AvibeShellUpdateCwd(shell);

    AvibeShellLineStart(shell);
    snprintf(prompt, sizeof(prompt), "%s> %s\n",
             shell->cwd[0] != 0 ? shell->cwd : "", text);
    AvibeShellPrint(shell, prompt);

    /* Eingebaute Befehle. */
    if (AvibeShellIsWord(text, "cls") || AvibeShellIsWord(text, "clear"))
    {
        AvibeShellClear(shell);
        return;
    }
    if (AvibeShellIsWord(text, "cd"))
    {
        const char *arg = text + 2;
        char path[AVIBE_SHELL_PATHLEN];
        size_t length;

        while (*arg == ' ' || *arg == '\t')
            arg++;
        strncpy(path, arg, sizeof(path) - 1);
        path[sizeof(path) - 1] = 0;
        length = strlen(path);
        if (length >= 2 && path[0] == '"' && path[length - 1] == '"')
        {
            memmove(path, path + 1, length - 2);
            path[length - 2] = 0;
        }

        if (path[0] == 0)
        {
            AvibeShellPrint(shell, shell->cwd[0] != 0 ? shell->cwd : "(Standard)");
            AvibeShellPrint(shell, "\n");
        }
        else if (AvibeShellChangeDir(shell, path))
        {
            shell->cwdFixed = TRUE;
            AvibeShellUpdateCwd(shell);
        }
        else
            AvibeShellPrint(shell, "cd: Ordner nicht gefunden\n");
        return;
    }

    job = (struct AvibeShellJob *)AllocVecTags(
        sizeof(*job), AVT_Type, MEMF_SHARED, AVT_ClearWithValue, 0, TAG_DONE);
    if (job == NULL)
    {
        AvibeShellPrint(shell, "[Nicht genug Speicher]\n");
        return;
    }

    InitSemaphore(&job->sem);
    job->owner = shell->mainTask;
    job->sigMask = AvibeShellSignalMask(shell);
    snprintf(job->command, sizeof(job->command), "%s", text);
    snprintf(job->dir, sizeof(job->dir), "%s", shell->cwd);
    shell->jobCounter++;
    snprintf(job->pipe, sizeof(job->pipe), "PIPE:avibe_shell_%08lx_%lu",
             (unsigned long)shell->mainTask, (unsigned long)shell->jobCounter);
    snprintf(job->childName, sizeof(job->childName), "Avibe Shell %08lx_%lu",
             (unsigned long)shell->mainTask, (unsigned long)shell->jobCounter);

    /*
     * Zusaetzliche Suchpfade (Einstellungen > Development): Der Befehl laeuft
     * ueber ein kleines Skript "Path ... ADD" + Befehl, weil die Prozesse
     * der Shell den Pfad der Amiga-Shell nicht erben.
     */
    if (AvibePrefsShellPath()[0] != 0)
    {
        const char *list = AvibePrefsShellPath();
        char path[AVIBE_SHELL_PATHLEN];
        char name[64];
        FILE *file;
        ULONG count = 0;

        snprintf(name, sizeof(name), "T:AvibeShell_%08lx_%lu",
                 (unsigned long)shell->mainTask,
                 (unsigned long)shell->jobCounter);
        file = fopen(name, "w");
        if (file != NULL)
        {
            fputs("Path", file);
            while (*list != 0)
            {
                size_t length = 0;

                while (*list == ',' || *list == ' ' || *list == '\t')
                    list++;
                while (list[length] != 0 && list[length] != ',')
                    length++;
                while (length > 0 && (list[length - 1] == ' ' ||
                                      list[length - 1] == '\t'))
                    length--;
                if (length > 0 && length < sizeof(path))
                {
                    memcpy(path, list, length);
                    path[length] = 0;
                    fprintf(file, " \"%s\"", path);
                    count++;
                }
                list += length;
                while (*list != 0 && *list != ',')
                    list++;
            }
            fprintf(file, " ADD QUIET\n%s\n", text);
            fclose(file);
            if (count > 0)
            {
                snprintf(job->script, sizeof(job->script), "%s", name);
                snprintf(job->command, sizeof(job->command), "Execute %s",
                         name);
            }
            else
                Delete(name);
        }
    }

    gStartJob = job;
    proc = CreateNewProcTags(
        NP_Entry, (APTR)AvibeShellWorker,
        NP_Name, "Avibe Shell Reader",
        NP_StackSize, 16384,
        TAG_DONE);
    if (proc == NULL)
    {
        gStartJob = NULL;
        if (job->script[0] != 0)
            Delete(job->script);
        FreeVec(job);
        AvibeShellPrint(shell, "[Hilfsprozess konnte nicht gestartet werden]\n");
        return;
    }

    shell->job = job;
    set(shell->stopButton, MUIA_Disabled, FALSE);
}

void AvibeShellAbort(struct AvibeShell *shell)
{
    struct AvibeShellJob *job = shell->job;
    struct Task *child;

    if (job == NULL)
        return;

    ObtainSemaphore(&job->sem);
    job->aborted = TRUE;
    ReleaseSemaphore(&job->sem);

    Forbid();
    child = FindTask(job->childName);
    if (child != NULL)
        Signal(child, SIGBREAKF_CTRL_C);
    Permit();

    AvibeShellLineStart(shell);
    if (child != NULL)
        AvibeShellPrint(shell, "^C\n");
    else
        AvibeShellPrint(shell, "[Befehlsprozess nicht gefunden: kein Abbruch "
                               "moeglich]\n");
}

void AvibeShellClear(struct AvibeShell *shell)
{
    if (shell->output == NULL)
        return;
    set(shell->output, MUIA_TextEditor_Contents, "");
    shell->lines = 0;
    shell->atLineStart = TRUE;
}

void AvibeShellFree(struct AvibeShell *shell)
{
    LONG i;

    if (!shell->ready)
        return;

    if (shell->job != NULL)
    {
        struct AvibeShellJob *job = shell->job;
        BOOL finished = FALSE;

        AvibeShellAbort(shell);

        /* Bis zu drei Sekunden auf das Ende des Hilfsprozesses warten. */
        for (i = 0; i < 30 && !finished; i++)
        {
            ObtainSemaphore(&job->sem);
            finished = job->finished;
            ReleaseSemaphore(&job->sem);
            if (!finished)
                Delay(5);
        }

        if (finished)
            FreeVec(job);
        else
        {
            /* Hilfsprozess haengt noch: er gibt den Lauf selbst frei. */
            ObtainSemaphore(&job->sem);
            job->detached = TRUE;
            ReleaseSemaphore(&job->sem);
        }
        shell->job = NULL;
    }

    for (i = 0; i < shell->historyCount; i++)
    {
        FreeVec(shell->history[i]);
        shell->history[i] = NULL;
    }
    shell->historyCount = 0;

    if (shell->inputClass != NULL)
    {
        MUI_DeleteCustomClass(shell->inputClass);
        shell->inputClass = NULL;
    }
    if (shell->sigBit >= 0)
    {
        FreeSignal(shell->sigBit);
        shell->sigBit = -1;
    }
    shell->ready = FALSE;
}
