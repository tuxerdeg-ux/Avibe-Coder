/*
 * avibe_locale.c - Kataloge laden und Texte liefern
 *
 * Avibe Coder - GNU LGPL
 */
#define __USE_INLINE__

#include <exec/types.h>
#include <libraries/locale.h>
#include <proto/exec.h>
#include <proto/locale.h>
#include <utility/tagitem.h>

#include "avibe_locale.h"
#include "avibe_msg.h"

struct Library *LocaleBase = NULL;
struct LocaleIFace *ILocale = NULL;

static struct Catalog *gCatalog = NULL;

BOOL AvibeLocaleInit(void)
{
    if (LocaleBase != NULL)
    {
        return TRUE;
    }

    LocaleBase = IExec->OpenLibrary("locale.library", 38);
    if (LocaleBase == NULL)
    {
        return FALSE;
    }
    ILocale = (struct LocaleIFace *)IExec->GetInterface(LocaleBase, "main", 1, NULL);
    if (ILocale == NULL)
    {
        IExec->CloseLibrary(LocaleBase);
        LocaleBase = NULL;
        return FALSE;
    }

    /* Katalog suchen: zuerst neben dem Programm, dann in LOCALE: */
    gCatalog = ILocale->OpenCatalog(NULL, "avibe.catalog",
                                    OC_BuiltInLanguage, "english",
                                    TAG_DONE);
    return TRUE;
}

void AvibeLocaleFree(void)
{
    if (gCatalog != NULL)
    {
        ILocale->CloseCatalog(gCatalog);
        gCatalog = NULL;
    }
    if (ILocale != NULL)
    {
        IExec->DropInterface((struct Interface *)ILocale);
        ILocale = NULL;
    }
    if (LocaleBase != NULL)
    {
        IExec->CloseLibrary(LocaleBase);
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
        return ILocale->GetCatalogStr(gCatalog, (LONG)id, text);
    }
    return text;
}
