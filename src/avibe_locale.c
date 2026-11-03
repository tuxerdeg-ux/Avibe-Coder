/*
 * avibe_locale.c - Kataloge laden und Texte liefern
 *
 * Avibe Coder - Copyright (C) 2026 Christian Foltin, alle Rechte vorbehalten
 */
#define __USE_INLINE__

#include <string.h>
#include <strings.h>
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
static BOOL gGerman = FALSE;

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

        /* Sprache fuer die Hilfedateien: erzwungene, sonst die der Einstellungen. */
        {
            const char *lang = forced[0] != '\0' ? forced : loc2;

            gGerman = (strncasecmp(lang, "deu", 3) == 0 ||
                       strncasecmp(lang, "ger", 3) == 0);
        }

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
        /* Zweiter Versuch mit der Sprache aus den Einstellungen ausdruecklich genannt
           (nicht, wenn AvibeLanguage eine Sprache erzwingt, z. B. "english"). */
        if (gCatalog == NULL && forced[0] == '\0' && loc2[0] != '\0')
            gCatalog = OpenCatalog(NULL, "avibe.catalog",
                                   OC_BuiltInLanguage, "english",
                                   OC_Language, loc2,
                                   TAG_DONE);
        if (gCatalog != NULL)
            AVIBE_LOG("Locale: Katalog geladen\n");
        else
            AVIBE_LOG("Locale: kein Katalog gefunden (englisch eingebaut)\n");
    }
    return TRUE;
}

BOOL AvibeLocaleIsGerman(void)
{
    return gGerman;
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
