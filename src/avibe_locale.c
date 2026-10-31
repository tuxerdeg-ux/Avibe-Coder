/*
 * avibe_locale.c - Kataloge laden und Texte liefern
 *
 * Avibe Coder - GNU LGPL
 */
#define __USE_INLINE__

#include <stdio.h>
#include <string.h>
#include <exec/types.h>
#include <libraries/locale.h>
#include <proto/exec.h>
#include <proto/locale.h>
#include <proto/dos.h>
#include <utility/tagitem.h>
#include <dos/var.h>
#include <dos/dos.h>

#include "avibe_locale.h"
#include "avibe_msg.h"
#include "avibe_log.h"

struct Library *LocaleBase = NULL;
struct LocaleIFace *ILocale = NULL;

static struct Catalog *gCatalog = NULL;

#ifdef AVIBE_DEV
/* Diagnose: liegt die Katalogdatei dort, wo OpenCatalog sucht, und ist sie lesbar? */
static void ProbeCatalog(const char *path)
{
    char line[200];
    UBYTE head[12];
    BPTR fh = Open(path, MODE_OLDFILE);
    LONG got = 0;

    if (fh == 0)
    {
        snprintf(line, sizeof(line), "Locale: %s: nicht vorhanden (DOS-Fehler %ld)\n",
                 path, (long)IoErr());
    }
    else
    {
        memset(head, 0, sizeof(head));
        got = Read(fh, head, sizeof(head));
        Close(fh);
        snprintf(line, sizeof(line), "Locale: %s: gelesen %ld Bytes, Kopf %.4s/%.4s\n",
                 path, (long)got, (const char *)head, (const char *)head + 8);
    }
    AvibeLog(line, (ULONG)strlen(line));
}

/* Hexdump der ersten Bytes (fuer den Vergleich mit einem System-Katalog). */
static void DumpHead(const char *path, ULONG offset, ULONG count)
{
    UBYTE buf[160];
    char line[200];
    BPTR fh = Open(path, MODE_OLDFILE);
    LONG got, i, n;

    if (fh == 0)
        return;
    if (offset > 0)
        ChangeFilePosition(fh, (int64)offset, OFFSET_BEGINNING);
    got = Read(fh, buf, count > sizeof(buf) ? (LONG)sizeof(buf) : (LONG)count);
    Close(fh);
    snprintf(line, sizeof(line), "Locale: Bytes ab %lu von %s:\n", (unsigned long)offset, path);
    AvibeLog(line, (ULONG)strlen(line));
    for (i = 0; i < got; i += 24)
    {
        char *o = line;

        for (n = i; n < i + 24 && n < got; n++)
            o += sprintf(o, "%02x ", (unsigned)buf[n]);
        *o++ = ' ';
        for (n = i; n < i + 24 && n < got; n++)
            *o++ = (buf[n] >= 32 && buf[n] < 127) ? (char)buf[n] : '.';
        *o++ = '\n';
        *o = '\0';
        AvibeLog(line, (ULONG)strlen(line));
    }
}

/* Erste fremde .catalog-Datei in LOCALE:Catalogs/<Sprache>/ vergleichsweise ausgeben. */
static void DumpSystemCatalog(const char *language)
{
    char dir[120];
    char full[200];
    BPTR lock;
    struct ExamineData *ed;
    APTR ctx;

    snprintf(dir, sizeof(dir), "LOCALE:Catalogs/%s", language);
    lock = Lock(dir, SHARED_LOCK);
    if (lock == 0)
        return;
    ctx = ObtainDirContextTags(EX_FileLockInput, lock, EX_DataFields, EXF_NAME | EXF_TYPE, TAG_END);
    if (ctx != NULL)
    {
        while ((ed = ExamineDir(ctx)) != NULL)
        {
            if (EXD_IS_FILE(ed) && strstr(ed->Name, ".catalog") != NULL &&
                strcmp(ed->Name, "avibe.catalog") != 0)
            {
                snprintf(full, sizeof(full), "%s/%s", dir, ed->Name);
                DumpHead(full, 0, 64);
                DumpHead(full, 96, 128);
                {
                    /* Kontrolle: laedt OpenCatalog diesen System-Katalog? */
                    char name[100];
                    struct Catalog *test;

                    snprintf(name, sizeof(name), "%s", ed->Name);
                    test = OpenCatalog(NULL, name, OC_BuiltInLanguage, "english", TAG_DONE);
                    if (test != NULL)
                        AVIBE_LOG("Locale: Kontrolle: System-Katalog wird geladen\n");
                    else
                        AVIBE_LOG("Locale: Kontrolle: System-Katalog wird NICHT geladen\n");
                    if (test != NULL)
                        CloseCatalog(test);
                }
                break;
            }
        }
        ReleaseDirContext(ctx);
    }
    UnLock(lock);
}
#endif

BOOL AvibeLocaleInit(void)
{
    if (LocaleBase != NULL)
    {
        return TRUE;
    }

    LocaleBase = OpenLibrary("locale.library", 38);
    if (LocaleBase == NULL)
    {
        return FALSE;
    }
    ILocale = (struct LocaleIFace *)GetInterface(LocaleBase, "main", 1, NULL);
    if (ILocale == NULL)
    {
        CloseLibrary(LocaleBase);
        LocaleBase = NULL;
        return FALSE;
    }

    /*
     * Katalog suchen: PROGDIR:Catalogs/<Sprache>/ und LOCALE:Catalogs/<Sprache>/.
     * Die Sprache kommt aus den Locale-Einstellungen; zum Ausprobieren
     * erzwingt die Umgebungsvariable AvibeLanguage (z. B. "german") eine Sprache
     * (Shell: SetEnv AvibeLanguage german).
     */
    {
        char forced[40];
        char loc2[40];
        struct Locale *loc = OpenLocale(NULL);

        loc2[0] = '\0';
        if (loc != NULL && loc->loc_PrefLanguages[0] != NULL)
        {
            strncpy(loc2, loc->loc_PrefLanguages[0], sizeof(loc2) - 1);
            loc2[sizeof(loc2) - 1] = '\0';
        }

        forced[0] = '\0';
        if (GetVar("AvibeLanguage", forced, sizeof(forced), GVF_GLOBAL_ONLY) <= 0)
            forced[0] = '\0';

        AVIBE_LOG("Locale: Sprache laut Einstellungen:\n");
        if (loc != NULL)
        {
#ifdef AVIBE_DEV
            if (loc->loc_PrefLanguages[0] != NULL)
                AvibeLog(loc->loc_PrefLanguages[0],
                         (ULONG)strlen(loc->loc_PrefLanguages[0]));
#endif
            AVIBE_LOG("\n");
            CloseLocale(loc);
        }

        if (forced[0] != '\0')
            gCatalog = OpenCatalog(NULL, "avibe.catalog",
                                   OC_BuiltInLanguage, "english",
                                   OC_Language, forced,
                                   TAG_DONE);
        else
            gCatalog = OpenCatalog(NULL, "avibe.catalog",
                                   OC_BuiltInLanguage, "english",
                                   TAG_DONE);
        /* Zweiter Versuch mit der Sprache aus den Einstellungen ausdruecklich genannt. */
        if (gCatalog == NULL && loc2[0] != '\0')
            gCatalog = OpenCatalog(NULL, "avibe.catalog",
                                   OC_BuiltInLanguage, "english",
                                   OC_Language, loc2,
                                   TAG_DONE);
#ifdef AVIBE_DEV
        {
            char path[160];

            snprintf(path, sizeof(path), "PROGDIR:Catalogs/%s/avibe.catalog",
                     loc2[0] != '\0' ? loc2 : "german");
            ProbeCatalog(path);
            snprintf(path, sizeof(path), "LOCALE:Catalogs/%s/avibe.catalog",
                     loc2[0] != '\0' ? loc2 : "german");
            ProbeCatalog(path);
            DumpSystemCatalog(loc2[0] != '\0' ? loc2 : "german");
            DumpHead(path, 96, 128);
        }
#endif
        if (gCatalog != NULL)
            AVIBE_LOG("Locale: Katalog geladen\n");
        else
            AVIBE_LOG("Locale: kein Katalog gefunden (englisch eingebaut)\n");
    }
    return TRUE;
}

void AvibeLocaleFree(void)
{
    if (gCatalog != NULL)
    {
        CloseCatalog(gCatalog);
        gCatalog = NULL;
    }
    if (ILocale != NULL)
    {
        DropInterface((struct Interface *)ILocale);
        ILocale = NULL;
    }
    if (LocaleBase != NULL)
    {
        CloseLibrary(LocaleBase);
        LocaleBase = NULL;
    }
}

CONST_STRPTR AvibeMsg(ULONG id)
{
    CONST_STRPTR text = "";
    ULONG lo = 0, hi = AVIBE_MSG_COUNT;

    /* Die Tabelle ist nach ID sortiert (Binaersuche). */
    while (lo < hi)
    {
        ULONG mid = (lo + hi) / 2;
        if (AvibeMsgTable[mid].id == id)
        {
            text = AvibeMsgTable[mid].text;
            break;
        }
        if (AvibeMsgTable[mid].id < id)
        {
            lo = mid + 1;
        }
        else
        {
            hi = mid;
        }
    }

    if (gCatalog != NULL && ILocale != NULL)
    {
        return GetCatalogStr(gCatalog, (LONG)id, text);
    }
    return text;
}
