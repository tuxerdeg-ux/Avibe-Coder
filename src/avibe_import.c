/*
 * Ordner importieren (siehe avibe_import.h).
 */

#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <exec/memory.h>
#include <exec/exectags.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "avibe_file.h"
#include "avibe_import.h"
#include "avibe_log.h"
#include "avibe_project.h"
#include "avibe_projectfile.h"
#include "avibe_projectgen.h"
#include "avibe_ui_state.h"
#include "avibe_locale.h"
#include "avibe_msg.h"

#define AVIBE_IMPORT_LOGLEN 8192

struct ImportLog
{
    char *text;
    ULONG used;
};

static void LogLine(struct ImportLog *log, const char *format, ...)
    __attribute__((format(printf, 2, 3)));

static void LogLine(struct ImportLog *log, const char *format, ...)
{
    va_list args;
    int n;

    if (log->text == NULL || log->used + 2 >= AVIBE_IMPORT_LOGLEN)
        return;
    va_start(args, format);
    n = vsnprintf(log->text + log->used, AVIBE_IMPORT_LOGLEN - log->used - 1,
                  format, args);
    va_end(args);
    if (n < 0)
        return;
    if ((ULONG)n >= AVIBE_IMPORT_LOGLEN - log->used - 1)
        n = (int)(AVIBE_IMPORT_LOGLEN - log->used - 2);
    log->used += (ULONG)n;
    log->text[log->used++] = '\n';
    log->text[log->used] = '\0';
}

static void WriteLog(struct ImportLog *log, CONST_STRPTR dir)
{
    char path[AVIBE_PROJECT_PATHLEN];
    LONG dosError = 0;

    if (log->text != NULL &&
        AvibeProjectJoinPath(path, sizeof(path), dir, AVIBE_IMPORT_LOGFILE))
        (void)AvibeFileWrite(path, log->text, &dosError);
}

/* Freien Namen fuer die Sicherung finden: Makefile.old, Makefile.old2 ... */
static BOOL BackupName(CONST_STRPTR dir, char *out, ULONG size)
{
    ULONG i;
    char name[24];

    for (i = 1; i <= 9; i++)
    {
        if (i == 1)
            snprintf(name, sizeof(name), "Makefile.old");
        else
            snprintf(name, sizeof(name), "Makefile.old%lu", (unsigned long)i);
        if (!AvibeProjectJoinPath(out, size, dir, name))
            return FALSE;
        if (!AvibeFileExists(out))
            return TRUE;
    }
    return FALSE;
}

/* Zaehlt die C-Dateien mit main(); die ersten max Pfade landen in names. */
static ULONG CountMains(CONST_STRPTR dir, const struct AvibeImportScan *scan,
                        char (*names)[AVIBE_IMPORT_PATHLEN], ULONG max)
{
    ULONG i, found = 0;
    char path[AVIBE_PROJECT_PATHLEN];

    for (i = 0; i < scan->sourceCount; i++)
    {
        STRPTR contents = NULL;
        ULONG length = 0;
        LONG dosError = 0;

        if (!AvibeProjectJoinPath(path, sizeof(path), dir, scan->sources[i]) ||
            !AvibeFileRead(path, &contents, &length, &dosError))
            continue;
        if (AvibeProjectHasMain(contents, length))
        {
            if (found < max)
                snprintf(names[found], AVIBE_IMPORT_PATHLEN, "%s",
                         scan->sources[i]);
            found++;
        }
        AvibeFileFree(contents);
    }
    return found;
}

BOOL AvibeImportFolder(Object *app, Object *window, CONST_STRPTR dir)
{
    char clean[AVIBE_PROJECT_PATHLEN];
    char infoPath[AVIBE_PROJECT_PATHLEN];
    char makePath[AVIBE_PROJECT_PATHLEN];
    char backup[AVIBE_PROJECT_PATHLEN];
    char folder[AVIBE_PROJECT_NAMELEN];
    char text[AVIBE_PROJECT_INFOTEXT];
    char suggest[AVIBE_PROJECT_FLAGSLEN];
    char mains[6][AVIBE_IMPORT_PATHLEN];
    ULONG mainCount;
    struct AvibeProjectInfo info;
    struct AvibeImportScan scan;
    struct ImportLog log;
    ULONG length;
    LONG dosError = 0;
    BOOL haveMake, oursMake = FALSE, moved = FALSE, ok = FALSE;
    ULONG i;

    snprintf(clean, sizeof(clean), "%s", dir != NULL ? dir : "");
    length = (ULONG)strlen(clean);
    while (length > 1 && clean[length - 1] == '/')
        clean[--length] = '\0';

    if (clean[0] == '\0' || !AvibeFileExists(clean) ||
        !AvibeProjectJoinPath(infoPath, sizeof(infoPath), clean,
                              AVIBE_PROJECT_FILE) ||
        !AvibeProjectJoinPath(makePath, sizeof(makePath), clean,
                              AVIBE_GEN_MAKEFILE))
    {
        AvibeUiShowMessage(app, window, MSG(MSG_IMPORT_FOLDER),
                           MSG(MSG_THE_FOLDER_DOES_NOT_EXIST));
        return FALSE;
    }
    if (AvibeFileExists(infoPath))
    {
        AvibeUiShowMessage(app, window, MSG(MSG_IMPORT_FOLDER),
                           MSG(MSG_THIS_FOLDER_ALREADY_CONTAINS_AN));
        return FALSE;
    }

    memset(&log, 0, sizeof(log));
    if (!AvibeImportScanAlloc(&scan))
    {
        AvibeUiShowMessage(app, window, MSG(MSG_IMPORT_FOLDER),
                           MSG(MSG_NOT_ENOUGH_MEMORY));
        return FALSE;
    }
    log.text = (char *)AllocVecTags(AVIBE_IMPORT_LOGLEN, AVT_Type,
                                    MEMF_PRIVATE, TAG_DONE);
    if (log.text == NULL)
    {
        AvibeImportScanFree(&scan);
        AvibeUiShowMessage(app, window, MSG(MSG_IMPORT_FOLDER),
                           MSG(MSG_NOT_ENOUGH_MEMORY));
        return FALSE;
    }
    log.text[0] = '\0';

    /* 1. Durchlauf: Kandidaten zum Auslassen sammeln; 2. Durchlauf: mit ihnen
       als Ausschlussliste zaehlen. */
    scan.collectSuggest = TRUE;
    AvibeProjectScanImport(clean, NULL, &scan);
    snprintf(suggest, sizeof(suggest), "%s", scan.suggest);
    scan.collectSuggest = FALSE;
    AvibeProjectScanImport(clean, suggest, &scan);
    mainCount = CountMains(clean, &scan, mains, 6);
    haveMake = AvibeFileExists(makePath);
    if (haveMake)
    {
        STRPTR old = NULL;
        ULONG oldLength = 0;

        if (AvibeFileRead(makePath, &old, &oldLength, &dosError))
        {
            oursMake = AvibeGenIsGeneratedMakefile(old, oldLength);
            AvibeFileFree(old);
        }
    }

    if (MUI_Request(app, window, 0, MSG(MSG_IMPORT_FOLDER),
                    MSG(MSG_IMPORT_CANCEL),
                    MSG(MSG_IMPORT_S_AS_AN_AVIBE),
                    clean, (unsigned long)scan.sourceCount,
                    (unsigned long)scan.incCount,
                    suggest[0] != '\0' ? MSG(MSG_SKIPPED_EXCLUDE_IN_AVIBE_PROJECT) : "",
                    suggest, suggest[0] != '\0' ? "\n" : "",
                    mainCount > 1 ? MSG(MSG_WARNING_SEVERAL_FILES_CONTAIN_MAIN) : "",
                    !haveMake ? MSG(MSG_THERE_IS_NO_MAKEFILE_YET)
                    : oursMake ? MSG(MSG_THE_EXISTING_AVIBE_MAKEFILE_WILL)
                               : MSG(MSG_THE_EXISTING_MAKEFILE_WILL_BE)) != 1)
        goto done;

    AvibeProjectFolderName(folder, sizeof(folder), clean);
    memset(&info, 0, sizeof(info));
    AvibeProjectCleanText(info.name, sizeof(info.name), folder);
    snprintf(info.make, sizeof(info.make), "make");
    snprintf(info.type, sizeof(info.type), "%s", AVIBE_TYPE_IMPORT);
    AvibeProjectCleanText(info.exclude, sizeof(info.exclude), suggest);
    AvibeGenTargetName(info.target, sizeof(info.target), folder);

    LogLine(&log, MSG(MSG_AVIBE_CODER_FOLDER_IMPORT));
    LogLine(&log, MSG(MSG_FOLDER_S), clean);
    LogLine(&log, MSG(MSG_PROJECT_NAME_S_TARGET_S), info.name, info.target);
    LogLine(&log, "%s", "");

    if (haveMake && !oursMake)
    {
        if (!BackupName(clean, backup, sizeof(backup)) ||
            !AvibeFileRename(makePath, backup))
        {
            LogLine(&log, MSG(MSG_ERROR_THE_EXISTING_MAKEFILE_COULD));
            AvibeUiShowMessage(app, window, MSG(MSG_IMPORT_FOLDER),
                               MSG(MSG_THE_EXISTING_MAKEFILE_COULD_NOT));
            WriteLog(&log, clean);
            goto done;
        }
        moved = TRUE;
        LogLine(&log, MSG(MSG_MAKEFILE_RENAMED_S), AvibeProjectBaseName(backup));
    }
    else if (haveMake)
        LogLine(&log, MSG(MSG_EXISTING_AVIBE_MAKEFILE_IS_REPLACE));
    else
        LogLine(&log, MSG(MSG_THERE_WAS_NO_MAKEFILE));

    AvibeProjectInfoFormat(&info, text, sizeof(text));
    if (!AvibeFileWrite(infoPath, text, &dosError))
    {
        LogLine(&log, MSG(MSG_ERROR_AVIBE_PROJECT_COULD_NOT), (long)dosError);
        goto failed;
    }
    LogLine(&log, MSG(MSG_AVIBE_PROJECT_CREATED_TYPE_IMPORT));

    /* Das neue Makefile ersetzt ein altes Avibe-Makefile; ein fremdes ist
       inzwischen weg, die Schreibfunktion fasst nur Avibe-Makefiles an. */
    if (!AvibeProjectWriteMakefile(clean, &info) ||
        !AvibeFileExists(makePath))
    {
        LogLine(&log, MSG(MSG_ERROR_THE_MAKEFILE_COULD_NOT));
        goto failed;
    }
    LogLine(&log, MSG(MSG_MAKEFILE_CREATED_LU_C_FILES),
            (unsigned long)scan.sourceCount);
    for (i = 0; i < scan.sourceCount; i++)
        LogLine(&log, "  %s", scan.sources[i]);
    if (suggest[0] != '\0')
        LogLine(&log, MSG(MSG_SKIPPED_EXCLUDE_S_LU_FOLDERS), suggest,
                (unsigned long)scan.excluded);
    else
        LogLine(&log, MSG(MSG_NOTHING_SKIPPED_EXCLUDE_IN_AVIBE));
    if (mainCount > 1)
    {
        ULONG shown = mainCount < 6 ? mainCount : 6;

        LogLine(&log, MSG(MSG_WARNING_LU_FILES_DEFINE_MAIN),
                (unsigned long)mainCount);
        for (i = 0; i < shown; i++)
            LogLine(&log, "  %s", mains[i]);
        if (mainCount > shown)
            LogLine(&log, MSG(MSG_AND_LU_MORE), (unsigned long)(mainCount - shown));
    }
    LogLine(&log, MSG(MSG_INCLUDE_FOLDERS_I_LU), (unsigned long)scan.incCount);
    for (i = 0; i < scan.incCount; i++)
        LogLine(&log, "  %s", scan.incDirs[i]);
    if (scan.skipped > 0)
        LogLine(&log, MSG(MSG_SKIPPED_LU_NAMES_WITH_SPACES),
                (unsigned long)scan.skipped);
    if (scan.truncated)
        LogLine(&log, MSG(MSG_NOTE_LIMITS_REACHED_AT_MOST), (unsigned long)AVIBE_IMPORT_MAX_SOURCES,
                (unsigned long)AVIBE_IMPORT_MAX_DIRS,
                (unsigned long)AVIBE_IMPORT_MAX_DEPTH);
    if (scan.sourceCount == 0)
        LogLine(&log, MSG(MSG_NOTE_NO_C_FILES_FOUND));
    LogLine(&log, "%s", "");
    LogLine(&log, MSG(MSG_NOTES_YOUR_OWN_SETTINGS_BELONG));
    LogLine(&log, MSG(MSG_REFRESH_PROJECT_TREE_RECREATES_THE));
    if (moved)
        LogLine(&log, MSG(MSG_THE_OLD_MAKEFILE_IS_IN),
                AvibeProjectBaseName(backup));
    WriteLog(&log, clean);
    ok = TRUE;
    goto done;

failed:
    /* Zurueck auf den Anfangszustand. */
    if (AvibeFileExists(infoPath))
        (void)AvibeFileDelete(infoPath);
    if (moved)
    {
        if (AvibeFileExists(makePath))
            (void)AvibeFileDelete(makePath);
        if (AvibeFileRename(backup, makePath))
            LogLine(&log, MSG(MSG_THE_OLD_MAKEFILE_WAS_RESTORED));
    }
    WriteLog(&log, clean);
    AvibeUiShowMessage(app, window, MSG(MSG_IMPORT_FOLDER),
                       MSG(MSG_THE_IMPORT_FAILED_AND_WAS));

done:
    FreeVec(log.text);
    AvibeImportScanFree(&scan);
    return ok;
}
