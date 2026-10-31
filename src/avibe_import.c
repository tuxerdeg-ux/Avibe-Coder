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
        AvibeUiShowMessage(app, window, "Ordner importieren",
                           "Der Ordner existiert nicht oder der Pfad ist "
                           "zu lang.");
        return FALSE;
    }
    if (AvibeFileExists(infoPath))
    {
        AvibeUiShowMessage(app, window, "Ordner importieren",
                           "In diesem Ordner gibt es schon eine "
                           "Avibe.project. Bitte \"Projekt oeffnen...\" "
                           "benutzen.");
        return FALSE;
    }

    memset(&log, 0, sizeof(log));
    if (!AvibeImportScanAlloc(&scan))
    {
        AvibeUiShowMessage(app, window, "Ordner importieren",
                           "Nicht genug Speicher.");
        return FALSE;
    }
    log.text = (char *)AllocVecTags(AVIBE_IMPORT_LOGLEN, AVT_Type,
                                    MEMF_PRIVATE, TAG_DONE);
    if (log.text == NULL)
    {
        AvibeImportScanFree(&scan);
        AvibeUiShowMessage(app, window, "Ordner importieren",
                           "Nicht genug Speicher.");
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

    if (MUI_Request(app, window, 0, "Ordner importieren",
                    "_Importieren|*_Abbrechen",
                    "\"%s\" als Avibe-Projekt importieren?\n\n"
                    "%lu C-Dateien, %lu Ordner mit Headern gefunden.\n"
                    "%s%s%s%s"
                    "%s\n"
                    "Es werden keine Quelldateien veraendert oder verschoben.",
                    clean, (unsigned long)scan.sourceCount,
                    (unsigned long)scan.incCount,
                    suggest[0] != '\0' ? "Ausgelassen (exclude in Avibe.project): " : "",
                    suggest, suggest[0] != '\0' ? "\n" : "",
                    mainCount > 1 ? "ACHTUNG: mehrere Dateien mit main(); das Makefile baut ein Programm. Ordner bitte in Avibe.project unter exclude eintragen.\n" : "",
                    !haveMake ? "Es gibt noch kein Makefile; Avibe erzeugt eines."
                    : oursMake ? "Das vorhandene Avibe-Makefile wird neu erzeugt."
                               : "Das vorhandene Makefile wird zu Makefile.old "
                                 "umbenannt, Avibe erzeugt ein neues.") != 1)
        goto done;

    AvibeProjectFolderName(folder, sizeof(folder), clean);
    memset(&info, 0, sizeof(info));
    AvibeProjectCleanText(info.name, sizeof(info.name), folder);
    snprintf(info.make, sizeof(info.make), "make");
    snprintf(info.type, sizeof(info.type), "%s", AVIBE_TYPE_IMPORT);
    AvibeProjectCleanText(info.exclude, sizeof(info.exclude), suggest);
    AvibeGenTargetName(info.target, sizeof(info.target), folder);

    LogLine(&log, "Avibe Coder - Import des Ordners");
    LogLine(&log, "Ordner: %s", clean);
    LogLine(&log, "Projektname: %s (Ziel: %s)", info.name, info.target);
    LogLine(&log, "%s", "");

    if (haveMake && !oursMake)
    {
        if (!BackupName(clean, backup, sizeof(backup)) ||
            !AvibeFileRename(makePath, backup))
        {
            LogLine(&log, "FEHLER: Das vorhandene Makefile konnte nicht "
                          "umbenannt werden. Nichts wurde veraendert.");
            AvibeUiShowMessage(app, window, "Ordner importieren",
                               "Das vorhandene Makefile konnte nicht "
                               "umbenannt werden. Es wurde nichts "
                               "veraendert.");
            WriteLog(&log, clean);
            goto done;
        }
        moved = TRUE;
        LogLine(&log, "Makefile umbenannt: %s", AvibeProjectBaseName(backup));
    }
    else if (haveMake)
        LogLine(&log, "Vorhandenes Avibe-Makefile wird ersetzt.");
    else
        LogLine(&log, "Es gab kein Makefile.");

    AvibeProjectInfoFormat(&info, text, sizeof(text));
    if (!AvibeFileWrite(infoPath, text, &dosError))
    {
        LogLine(&log, "FEHLER: Avibe.project konnte nicht geschrieben werden "
                      "(Fehler %ld).", (long)dosError);
        goto failed;
    }
    LogLine(&log, "Avibe.project angelegt (Typ import, make-Befehl make).");

    /* Das neue Makefile ersetzt ein altes Avibe-Makefile; ein fremdes ist
       inzwischen weg, die Schreibfunktion fasst nur Avibe-Makefiles an. */
    if (!AvibeProjectWriteMakefile(clean, &info) ||
        !AvibeFileExists(makePath))
    {
        LogLine(&log, "FEHLER: Das Makefile konnte nicht erzeugt werden.");
        goto failed;
    }
    LogLine(&log, "Makefile erzeugt: %lu C-Dateien.",
            (unsigned long)scan.sourceCount);
    for (i = 0; i < scan.sourceCount; i++)
        LogLine(&log, "  %s", scan.sources[i]);
    if (suggest[0] != '\0')
        LogLine(&log, "Ausgelassen (exclude=%s): %lu Ordner/Dateien nicht "
                      "durchsucht. Aenderbar in Avibe.project.", suggest,
                (unsigned long)scan.excluded);
    else
        LogLine(&log, "Nichts ausgelassen (exclude= in Avibe.project, durch "
                      "Komma getrennt, schliesst Ordner aus).");
    if (mainCount > 1)
    {
        ULONG shown = mainCount < 6 ? mainCount : 6;

        LogLine(&log, "ACHTUNG: %lu Dateien definieren main(); das Makefile "
                      "baut daraus ein Programm und der Linker wird "
                      "scheitern. Ordner mit eigenen Programmen bitte in "
                      "Avibe.project unter exclude eintragen und "
                      "\"Projektbaum aktualisieren\" waehlen:",
                (unsigned long)mainCount);
        for (i = 0; i < shown; i++)
            LogLine(&log, "  %s", mains[i]);
        if (mainCount > shown)
            LogLine(&log, "  ... und %lu weitere", (unsigned long)(mainCount - shown));
    }
    LogLine(&log, "Include-Ordner (-I): %lu", (unsigned long)scan.incCount);
    for (i = 0; i < scan.incCount; i++)
        LogLine(&log, "  %s", scan.incDirs[i]);
    if (scan.skipped > 0)
        LogLine(&log, "Uebersprungen: %lu Namen mit Leerzeichen oder "
                      "Sonderzeichen (passen nicht in ein Makefile).",
                (unsigned long)scan.skipped);
    if (scan.truncated)
        LogLine(&log, "Hinweis: Grenzen erreicht (hoechstens %lu C-Dateien, "
                      "%lu Include-Ordner, Tiefe %lu); der Rest fehlt im "
                      "Makefile.", (unsigned long)AVIBE_IMPORT_MAX_SOURCES,
                (unsigned long)AVIBE_IMPORT_MAX_DIRS,
                (unsigned long)AVIBE_IMPORT_MAX_DEPTH);
    if (scan.sourceCount == 0)
        LogLine(&log, "Hinweis: Keine C-Dateien gefunden; das Makefile baut "
                      "nichts.");
    LogLine(&log, "%s", "");
    LogLine(&log, "Hinweise: Eigene Einstellungen gehoeren in Makefile.user "
                  "und in Avibe.project (cflags, ldflags).");
    LogLine(&log, "\"Projektbaum aktualisieren\" erzeugt das Makefile neu, "
                  "wenn Dateien dazukommen.");
    if (moved)
        LogLine(&log, "Das alte Makefile liegt als %s im Ordner.",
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
            LogLine(&log, "Das alte Makefile wurde wiederhergestellt.");
    }
    WriteLog(&log, clean);
    AvibeUiShowMessage(app, window, "Ordner importieren",
                       "Der Import ist fehlgeschlagen und wurde "
                       "zurueckgenommen. Details in Avibe-Import.log.");

done:
    FreeVec(log.text);
    AvibeImportScanFree(&scan);
    return ok;
}
