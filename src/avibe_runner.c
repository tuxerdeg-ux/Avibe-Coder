/*
 * Asynchroner Befehlslauf (siehe avibe_runner.h). Der Hilfsprozess benutzt
 * bewusst keine C-Bibliothek.
 */

#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <exec/memory.h>
#include <exec/exectags.h>
#include <exec/semaphores.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <dos/dosextens.h>

#include <proto/exec.h>
#include <proto/dos.h>

#include <stdio.h>
#include <string.h>

#include "avibe_runner.h"

#define AVIBE_RUNNER_BUFSIZE  16384UL
#define AVIBE_RUNNER_CMDLEN   512
#define AVIBE_RUNNER_PATHLEN  512

struct AvibeRunner
{
    struct SignalSemaphore sem;
    struct Task *owner;
    ULONG sigMask;
    char command[AVIBE_RUNNER_CMDLEN];
    char dir[AVIBE_RUNNER_PATHLEN];
    char pipe[64];
    char childName[48];
    char script[64];              /* Hilfsskript mit Path-Zeile (leer = keins) */
    ULONG used;
    BOOL finished;
    BOOL failed;
    BOOL aborted;
    BOOL detached;
    UBYTE buf[AVIBE_RUNNER_BUFSIZE];
};

static struct AvibeRunner *gStartRunner = NULL;
static ULONG gRunnerCounter = 0;

/* Daten an das Hauptprogramm uebergeben; wartet, wenn der Puffer voll ist. */
static void RunnerPush(struct AvibeRunner *run, const UBYTE *data, LONG n)
{
    for (;;)
    {
        ObtainSemaphore(&run->sem);
        if (run->detached)
        {
            ReleaseSemaphore(&run->sem);
            return;
        }
        if (run->used + (ULONG)n <= AVIBE_RUNNER_BUFSIZE)
        {
            CopyMem((APTR)data, run->buf + run->used, (ULONG)n);
            run->used += (ULONG)n;
            ReleaseSemaphore(&run->sem);
            Signal(run->owner, run->sigMask);
            return;
        }
        ReleaseSemaphore(&run->sem);
        Signal(run->owner, run->sigMask);
        Delay(5);
    }
}

static LONG RunnerWorker(STRPTR args, LONG length, APTR sysbase)
{
    struct AvibeRunner *run = gStartRunner;
    struct Task *owner;
    ULONG mask;
    BPTR wr = 0, rd = 0, nil = 0, lock = 0, oldDir = 0;
    BOOL started = FALSE;
    BOOL failed = FALSE;
    UBYTE chunk[2048];

    (void)args;
    (void)length;
    (void)sysbase;

    if (run == NULL)
        return 20;
    gStartRunner = NULL;
    owner = run->owner;
    mask = run->sigMask;

    wr = Open(run->pipe, MODE_NEWFILE);
    if (wr != 0)
        rd = Open(run->pipe, MODE_OLDFILE);
    nil = Open("NIL:", MODE_OLDFILE);

    if (wr != 0 && rd != 0 && nil != 0)
    {
        LONG rc;

        if (run->dir[0] != 0)
            lock = Lock(run->dir, SHARED_LOCK);
        if (lock != 0)
            oldDir = SetCurrentDir(lock);

        rc = SystemTags(run->command,
                        SYS_Input, nil,
                        SYS_Output, wr,
                        SYS_Asynch, TRUE,
                        NP_Name, run->childName,
                        /* Fehlermeldungen (gcc, ld) in dieselbe Pipe; die
                           Ausgabe schliesst das System, nicht der Fehlerkanal. */
                        SYS_Error, wr,
                        SYS_CloseError, FALSE,
                        TAG_DONE);

        if (lock != 0)
            SetCurrentDir(oldDir);

        if (rc == -1)
        {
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
            RunnerPush(run, chunk, n);
        }
    }

    if (rd != 0)
        Close(rd);
    if (lock != 0)
        UnLock(lock);
    if (run->script[0] != 0)
        Delete(run->script);

    ObtainSemaphore(&run->sem);
    if (run->detached)
    {
        ReleaseSemaphore(&run->sem);
        FreeVec(run);
        return 0;
    }
    run->failed = failed;
    run->finished = TRUE;
    ReleaseSemaphore(&run->sem);

    /* run gehoert ab hier dem Hauptprogramm. */
    Signal(owner, mask);
    return 0;
}

/*
 * Skript "Path ... ADD QUIET" + Befehl schreiben; die Prozesse des Laufs
 * erben den Suchpfad der Amiga-Shell nicht. TRUE, wenn der Befehl jetzt
 * "Execute <skript>" ist.
 */
static BOOL RunnerWriteScript(struct AvibeRunner *run, CONST_STRPTR command,
                              CONST_STRPTR paths, CONST_STRPTR tag)
{
    char name[64];
    char path[AVIBE_RUNNER_PATHLEN];
    const char *list = paths;
    FILE *file;
    ULONG count = 0;

    snprintf(name, sizeof(name), "T:Avibe_%s_%08lx_%lu", tag,
             (unsigned long)run->owner, (unsigned long)gRunnerCounter);
    file = fopen(name, "w");
    if (file == NULL)
        return FALSE;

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
    fprintf(file, " ADD QUIET\n%s\n", command);
    fclose(file);

    if (count == 0)
    {
        Delete(name);
        return FALSE;
    }
    snprintf(run->script, sizeof(run->script), "%s", name);
    snprintf(run->command, sizeof(run->command), "Execute %s", name);
    return TRUE;
}

struct AvibeRunner *AvibeRunnerStart(CONST_STRPTR command, CONST_STRPTR dir,
                                     struct Task *owner, ULONG sigMask,
                                     CONST_STRPTR tag, CONST_STRPTR paths)
{
    struct AvibeRunner *run;
    struct Process *proc;

    run = (struct AvibeRunner *)AllocVecTags(
        sizeof(*run), AVT_Type, MEMF_SHARED, AVT_ClearWithValue, 0, TAG_DONE);
    if (run == NULL)
        return NULL;

    InitSemaphore(&run->sem);
    run->owner = owner;
    run->sigMask = sigMask;
    snprintf(run->command, sizeof(run->command), "%s", command);
    snprintf(run->dir, sizeof(run->dir), "%s", dir != NULL ? dir : "");
    gRunnerCounter++;
    snprintf(run->pipe, sizeof(run->pipe), "PIPE:avibe_%s_%08lx_%lu", tag,
             (unsigned long)owner, (unsigned long)gRunnerCounter);
    snprintf(run->childName, sizeof(run->childName), "Avibe %s %08lx_%lu", tag,
             (unsigned long)owner, (unsigned long)gRunnerCounter);

    if (paths != NULL && paths[0] != 0)
        RunnerWriteScript(run, command, paths, tag);

    gStartRunner = run;
    proc = CreateNewProcTags(
        NP_Entry, (APTR)RunnerWorker,
        NP_Name, "Avibe Build Reader",
        NP_StackSize, 16384,
        TAG_DONE);
    if (proc == NULL)
    {
        gStartRunner = NULL;
        if (run->script[0] != 0)
            Delete(run->script);
        FreeVec(run);
        return NULL;
    }
    return run;
}

ULONG AvibeRunnerRead(struct AvibeRunner *run, UBYTE *dest, ULONG max,
                      BOOL *finished, BOOL *failed, BOOL *aborted)
{
    ULONG n;

    ObtainSemaphore(&run->sem);
    n = run->used < max ? run->used : max;
    if (n > 0)
    {
        CopyMem(run->buf, dest, n);
        if (n < run->used)
            memmove(run->buf, run->buf + n, run->used - n);
        run->used -= n;
    }
    *finished = run->finished && run->used == 0;
    *failed = run->failed;
    *aborted = run->aborted;
    ReleaseSemaphore(&run->sem);
    return n;
}

void AvibeRunnerAbort(struct AvibeRunner *run)
{
    struct Task *child;

    ObtainSemaphore(&run->sem);
    run->aborted = TRUE;
    ReleaseSemaphore(&run->sem);

    Forbid();
    child = FindTask(run->childName);
    if (child != NULL)
        Signal(child, SIGBREAKF_CTRL_C);
    Permit();
}

void AvibeRunnerFree(struct AvibeRunner *run)
{
    BOOL finished;
    LONG i;

    if (run == NULL)
        return;

    ObtainSemaphore(&run->sem);
    finished = run->finished;
    ReleaseSemaphore(&run->sem);

    if (!finished)
    {
        AvibeRunnerAbort(run);
        /* Bis zu drei Sekunden auf das Ende des Hilfsprozesses warten. */
        for (i = 0; i < 30 && !finished; i++)
        {
            ObtainSemaphore(&run->sem);
            finished = run->finished;
            ReleaseSemaphore(&run->sem);
            if (!finished)
                Delay(5);
        }
    }

    if (finished)
        FreeVec(run);
    else
    {
        /* Hilfsprozess haengt noch: er gibt den Lauf selbst frei. */
        ObtainSemaphore(&run->sem);
        run->detached = TRUE;
        ReleaseSemaphore(&run->sem);
    }
}
