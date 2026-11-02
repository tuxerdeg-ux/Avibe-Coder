#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <exec/exectags.h>
#include <dos/dos.h>
#include <dos/errors.h>
#include <interfaces/dos.h>

#include <proto/exec.h>

#include <string.h>

#include "avibe_file.h"
#include "avibe_log.h"

#define AVIBE_FILE_READ_BUFFER_SIZE 4096UL
/* Schreibblock: gross, damit bei 6-MB-Dateien nicht ~1500 DOS-Aufrufe noetig sind. */
#define AVIBE_FILE_WRITE_BLOCK_SIZE 262144UL

struct AvibeDosContext
{
    struct Library *base;
    struct DOSIFace *dos;
};

static BOOL AvibeDosOpen(struct AvibeDosContext *context, LONG *dosError)
{
    context->base = OpenLibrary("dos.library", 0);
    if (context->base == NULL)
    {
        if (dosError != NULL)
            *dosError = ERROR_NO_FREE_STORE;
        return FALSE;
    }

    context->dos = (struct DOSIFace *)
        GetInterface(context->base, "main", 1, NULL);
    if (context->dos == NULL)
    {
        CloseLibrary(context->base);
        context->base = NULL;
        if (dosError != NULL)
            *dosError = ERROR_NO_FREE_STORE;
        return FALSE;
    }

    return TRUE;
}

static void AvibeDosClose(struct AvibeDosContext *context)
{
    if (context->dos != NULL)
    {
        DropInterface((struct Interface *)context->dos);
        context->dos = NULL;
    }

    if (context->base != NULL)
    {
        CloseLibrary(context->base);
        context->base = NULL;
    }
}

BOOL AvibeFileRead(CONST_STRPTR path, STRPTR *contents, ULONG *length,
                   LONG *dosError)
{
    struct AvibeDosContext context = { NULL, NULL };
    BPTR file = 0;
    STRPTR buffer = NULL;
    ULONG capacity = AVIBE_FILE_READ_BUFFER_SIZE;
    ULONG used = 0;
    BOOL success = FALSE;
    LONG error = 0;

    if (contents != NULL)
        *contents = NULL;
    if (length != NULL)
        *length = 0;
    if (dosError != NULL)
        *dosError = 0;

    if (path == NULL || contents == NULL || length == NULL)
        return FALSE;

    if (!AvibeDosOpen(&context, &error))
        goto cleanup;

    file = context.dos->Open(path, MODE_OLDFILE);
    if (file == 0)
    {
        error = context.dos->IoErr();
        goto cleanup;
    }

    buffer = (STRPTR)AllocVecTags(capacity, AVT_Type, MEMF_PRIVATE, TAG_DONE);
    if (buffer == NULL)
    {
        error = ERROR_NO_FREE_STORE;
        goto cleanup;
    }

    for (;;)
    {
        LONG bytesRead;
        ULONG available;

        if (used + 1 >= capacity)
        {
            ULONG newCapacity;
            STRPTR newBuffer;

            if (capacity > 0x7fffffffUL / 2)
            {
                error = ERROR_OBJECT_TOO_LARGE;
                goto cleanup;
            }

            newCapacity = capacity * 2;
            newBuffer = (STRPTR)AllocVecTags(newCapacity,
                                             AVT_Type, MEMF_PRIVATE,
                                             TAG_DONE);
            if (newBuffer == NULL)
            {
                error = ERROR_NO_FREE_STORE;
                goto cleanup;
            }

            CopyMem(buffer, newBuffer, used);
            FreeVec(buffer);
            buffer = newBuffer;
            capacity = newCapacity;
        }

        available = capacity - used - 1;
        bytesRead = context.dos->Read(file, buffer + used,
                                      (LONG)available);
        if (bytesRead < 0)
        {
            error = context.dos->IoErr();
            goto cleanup;
        }
        if (bytesRead == 0)
            break;

        used += (ULONG)bytesRead;
    }

    if (memchr(buffer, '\0', used) != NULL)
    {
        error = ERROR_BAD_NUMBER;
        goto cleanup;
    }

    buffer[used] = '\0';
    if (context.dos->Close(file) == DOSFALSE)
    {
        file = 0;
        error = context.dos->IoErr();
        goto cleanup;
    }
    file = 0;

    *contents = buffer;
    *length = used;
    buffer = NULL;
    success = TRUE;

cleanup:
    if (file != 0)
    {
        if (context.dos->Close(file) == DOSFALSE && error == 0)
            error = context.dos->IoErr();
    }
    if (buffer != NULL)
        FreeVec(buffer);
    AvibeDosClose(&context);

    if (dosError != NULL)
        *dosError = error;
    return success;
}

BOOL AvibeFileWrite(CONST_STRPTR path, CONST_STRPTR contents,
                    LONG *dosError)
{
    struct AvibeDosContext context = { NULL, NULL };
    BPTR file = 0;
    ULONG remaining;
    CONST_STRPTR position;
    BOOL success = FALSE;
    LONG error = 0;

    if (dosError != NULL)
        *dosError = 0;
    if (path == NULL || contents == NULL)
        return FALSE;

    if (!AvibeDosOpen(&context, &error))
        goto cleanup;

    AVIBE_LOG("FILE: DOS oeffnet Zieldatei\n");
    file = context.dos->Open(path, MODE_NEWFILE);
    if (file == 0)
    {
        AvibeLogEvent("FILE: FEHLER Open, IoErr", (ULONG)context.dos->IoErr());
        error = context.dos->IoErr();
        goto cleanup;
    }
    AVIBE_LOG("FILE: Zieldatei geoeffnet\n");

    remaining = (ULONG)strlen(contents);
    AvibeLogEvent("FILE: zu schreibende Bytes", remaining);
    position = contents;
    while (remaining != 0)
    {
        LONG bytesToWrite = remaining > AVIBE_FILE_WRITE_BLOCK_SIZE
            ? (LONG)AVIBE_FILE_WRITE_BLOCK_SIZE
            : (LONG)remaining;
        LONG bytesWritten = context.dos->Write(file, position, bytesToWrite);

        if (bytesWritten <= 0)
        {
            AvibeLogEvent("FILE: FEHLER Write, IoErr", (ULONG)context.dos->IoErr());
            error = context.dos->IoErr();
            goto cleanup;
        }

        position += bytesWritten;
        remaining -= (ULONG)bytesWritten;
    }
    AVIBE_LOG("FILE: alle Bytes geschrieben\n");

    AVIBE_LOG("FILE: DOS schliesst Datei\n");
    if (context.dos->Close(file) == DOSFALSE)
    {
        file = 0;
        error = context.dos->IoErr();
        goto cleanup;
    }
    file = 0;
    success = TRUE;

cleanup:
    if (file != 0)
    {
        if (context.dos->Close(file) == DOSFALSE && error == 0)
            error = context.dos->IoErr();
    }
    AvibeDosClose(&context);

    if (dosError != NULL)
        *dosError = error;
    return success;
}

static LONG AvibeFileLower(LONG c)
{
    return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
}

/*
 * Prueft, ob zwei Pfade dieselbe Datei meinen. Zuerst ueber die DOS-Locks
 * (SameLock), damit auch Geraetenamen, Assigns und relative Pfade passen;
 * ist ein Lock nicht moeglich, werden die Pfade ohne Beachtung der
 * Gross-/Kleinschreibung verglichen.
 */
BOOL AvibeFileIsSame(CONST_STRPTR first, CONST_STRPTR second)
{
    struct AvibeDosContext context = { NULL, NULL };
    LONG error = 0;
    BOOL same = FALSE;
    BOOL decided = FALSE;

    if (first == NULL || second == NULL)
        return FALSE;

    if (AvibeDosOpen(&context, &error))
    {
        BPTR lockA = context.dos->Lock(first, SHARED_LOCK);
        BPTR lockB = context.dos->Lock(second, SHARED_LOCK);

        if (lockA != 0 && lockB != 0)
        {
            same = context.dos->SameLock(lockA, lockB) == LOCK_SAME;
            decided = TRUE;
        }
        if (lockA != 0)
            context.dos->UnLock(lockA);
        if (lockB != 0)
            context.dos->UnLock(lockB);
        AvibeDosClose(&context);
    }

    if (!decided)
    {
        CONST_STRPTR a = first;
        CONST_STRPTR b = second;

        while (*a != '\0' && *b != '\0' &&
               AvibeFileLower((LONG)*a) == AvibeFileLower((LONG)*b))
        {
            a++;
            b++;
        }
        same = (*a == '\0' && *b == '\0');
    }

    return same;
}

BOOL AvibeFileGetVar(CONST_STRPTR name, STRPTR out, ULONG size)
{
    struct AvibeDosContext context = { NULL, NULL };
    BOOL ok = FALSE;

    if (name != NULL && out != NULL && size > 1 && AvibeDosOpen(&context, NULL))
    {
        ok = context.dos->GetVar(name, out, (LONG)size, 0) > 0;
        AvibeDosClose(&context);
    }
    return ok;
}

BOOL AvibeFileExists(CONST_STRPTR path)
{
    struct AvibeDosContext context = { NULL, NULL };
    BOOL exists = FALSE;

    if (path != NULL && AvibeDosOpen(&context, NULL))
    {
        BPTR lock = context.dos->Lock(path, SHARED_LOCK);

        if (lock != 0)
        {
            exists = TRUE;
            context.dos->UnLock(lock);
        }
        AvibeDosClose(&context);
    }
    return exists;
}

/* "<path>.bak" in einem mit FreeVec freizugebenden Puffer. */
static STRPTR AvibeFileBackupName(CONST_STRPTR path)
{
    ULONG length = (ULONG)strlen(path);
    STRPTR name = (STRPTR)AllocVecTags(length + 5, AVT_Type, MEMF_PRIVATE,
                                       TAG_DONE);

    if (name != NULL)
    {
        CopyMem(path, name, length);
        CopyMem(".bak", name + length, 5);
    }
    return name;
}

BOOL AvibeFileBackup(CONST_STRPTR path)
{
    struct AvibeDosContext context = { NULL, NULL };
    STRPTR backup;
    BOOL ok = FALSE;

    if (path == NULL)
        return FALSE;
    if (!AvibeFileExists(path))
        return TRUE;

    backup = AvibeFileBackupName(path);
    if (backup == NULL)
        return FALSE;

    if (AvibeDosOpen(&context, NULL))
    {
        context.dos->Delete(backup);
        ok = context.dos->Rename(path, backup) != DOSFALSE;
        AvibeDosClose(&context);
    }
    FreeVec(backup);
    return ok;
}

void AvibeFileRestoreBackup(CONST_STRPTR path)
{
    struct AvibeDosContext context = { NULL, NULL };
    STRPTR backup;

    if (path == NULL)
        return;
    backup = AvibeFileBackupName(path);
    if (backup == NULL)
        return;

    if (AvibeFileExists(backup) && AvibeDosOpen(&context, NULL))
    {
        context.dos->Delete(path);
        context.dos->Rename(backup, path);
        AvibeDosClose(&context);
    }
    FreeVec(backup);
}

BOOL AvibeFileMakeDir(CONST_STRPTR path)
{
    struct AvibeDosContext context = { NULL, NULL };
    BOOL ok = FALSE;

    if (path == NULL)
        return FALSE;
    if (AvibeFileExists(path))
        return TRUE;

    if (AvibeDosOpen(&context, NULL))
    {
        BPTR lock = context.dos->CreateDir(path);

        if (lock != 0)
        {
            context.dos->UnLock(lock);
            ok = TRUE;
        }
        AvibeDosClose(&context);
    }
    return ok;
}

BOOL AvibeFileDelete(CONST_STRPTR path)
{
    struct AvibeDosContext context = { NULL, NULL };
    BOOL ok = FALSE;

    if (path != NULL && AvibeDosOpen(&context, NULL))
    {
        ok = context.dos->Delete(path) != DOSFALSE;
        AvibeDosClose(&context);
    }
    return ok;
}

BOOL AvibeFileRename(CONST_STRPTR oldPath, CONST_STRPTR newPath)
{
    struct AvibeDosContext context = { NULL, NULL };
    BOOL ok = FALSE;

    if (oldPath != NULL && newPath != NULL && AvibeDosOpen(&context, NULL))
    {
        ok = context.dos->Rename(oldPath, newPath) != DOSFALSE;
        AvibeDosClose(&context);
    }
    return ok;
}

void AvibeFileFree(APTR buffer)
{
    if (buffer != NULL)
        FreeVec(buffer);
}
