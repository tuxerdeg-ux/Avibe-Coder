#ifndef AVIBE_SYMLIST_H
#define AVIBE_SYMLIST_H

/*
 * Die Listen Fkt (Funktionen), Str (Zeichenketten) und Sym (Symbole) im
 * rechten Seitenbereich. Sie zeigen die Fundstellen des aktiven Dokuments,
 * ermittelt von avibe.library (AvibeScanSymbols, API 1.2). Ein Doppelklick
 * springt im Editor zur Stelle. Nach einer Textaenderung wird erst nach einer
 * kurzen Pause neu gelesen; beim Wechsel des Dokuments sofort.
 */

#include <exec/types.h>
#include <libraries/mui.h>

#include "avibe_debounce.h"

struct AvibeSymbol;
struct AvibeWorkspace;

#define AVIBE_ID_SYMLIST_FUNC 330   /* Doppelklick in der Liste Fkt */
#define AVIBE_ID_SYMLIST_STR  331   /* ... in der Liste Str */
#define AVIBE_ID_SYMLIST_SYM  332   /* ... in der Liste Sym */

#define AVIBE_SYMLIST_KINDS     3
#define AVIBE_SYMLIST_MAX       5000UL      /* Eintraege je Dokument */
#define AVIBE_SYMLIST_MAX_LINES 150000UL    /* groessere Dokumente werden nicht gelesen */
#define AVIBE_SYMLIST_DELAY_US  800000UL    /* Pause nach der letzten Aenderung */
#define AVIBE_SYMLIST_ROWLEN    96

struct AvibeSymList
{
    Object *views[AVIBE_SYMLIST_KINDS];     /* NListview je Reiter */
    Object *lists[AVIBE_SYMLIST_KINDS];     /* NList je Reiter */
    Object *summaryText;                    /* Zeile unter den Reitern */

    struct AvibeDebounce debounce;
    BOOL debounceOpen;
    BOOL pending;                           /* Pause laeuft */
    ULONG seenRevision;                     /* Revision beim Start der Pause */

    /* Stand der angezeigten Listen */
    struct AvibeDocument *doc;
    ULONG docRevision;
    ULONG docLanguage;
    BOOL valid;

    struct AvibeSymbol *syms;               /* alle Eintraege */
    ULONG count;
    ULONG *index[AVIBE_SYMLIST_KINDS];      /* Zeile der Liste -> Eintrag in syms */
    ULONG indexCount[AVIBE_SYMLIST_KINDS];
    char *rows;                             /* Zeilentexte, count * ROWLEN */
    char summary[160];
};

BOOL AvibeSymListInit(struct AvibeSymList *sl);

/* Erzeugt die drei Listen (views/lists) und die Zusammenfassung; danach
   in den Reitern des Layouts verwenden. */
BOOL AvibeSymListCreateViews(struct AvibeSymList *sl);

/* Doppelklick-Benachrichtigungen einrichten. */
void AvibeSymListAttach(struct AvibeSymList *sl, Object *app);

/* In der Hauptschleife aufrufen: Listen nachfuehren. */
void AvibeSymListPoll(struct AvibeSymList *sl, struct AvibeWorkspace *ws);

/* Doppelklick bearbeiten; TRUE, wenn returnID zu den Listen gehoerte. */
BOOL AvibeSymListHandle(struct AvibeSymList *sl, struct AvibeWorkspace *ws,
                        LONG returnID);

ULONG AvibeSymListSignalMask(const struct AvibeSymList *sl);
void AvibeSymListFree(struct AvibeSymList *sl);

#endif /* AVIBE_SYMLIST_H */
