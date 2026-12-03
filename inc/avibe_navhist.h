/*
 * Avibe Coder - Positionsverlauf (Zurueck / Vorwaerts)
 *
 * Reine Logik ohne MUI: zwei Stapel mit besuchten Stellen (Datei, Zeile,
 * Spalte), wie "Zurueck" und "Vorwaerts" im Browser. Eine Stelle wird
 * gemerkt, bevor ein Sprung (Nachschlagen, Gehe zu Zeile, Fundstelle ...) sie
 * verlaesst. Getestet in tests/navhist_test.c.
 */
#ifndef AVIBE_NAVHIST_H
#define AVIBE_NAVHIST_H

#include <exec/types.h>

#define AVIBE_NAV_MAX     50
#define AVIBE_NAV_PATHLEN 256

struct AvibeNavPlace
{
    char path[AVIBE_NAV_PATHLEN];
    ULONG line;      /* 1-basiert */
    ULONG column;    /* 0-basiert */
};

struct AvibeNavHist
{
    struct AvibeNavPlace back[AVIBE_NAV_MAX];
    ULONG backCount;
    struct AvibeNavPlace fwd[AVIBE_NAV_MAX];
    ULONG fwdCount;
};

void AvibeNavHistInit(struct AvibeNavHist *h);

/* Merkt die Stelle, die ein Sprung verlaesst; loescht den Vorwaerts-Stapel.
   Leere Pfade und die Wiederholung der obersten Stelle werden ignoriert. */
void AvibeNavHistPush(struct AvibeNavHist *h, const struct AvibeNavPlace *place);

/* Zurueck von 'cur' (aktuelle Stelle, darf NULL sein) : liefert die Zielstelle
   in 'out'. 'cur' kommt auf den Vorwaerts-Stapel. FALSE, wenn nichts mehr da ist. */
BOOL AvibeNavHistBack(struct AvibeNavHist *h, const struct AvibeNavPlace *cur,
                      struct AvibeNavPlace *out);

/* Vorwaerts: Gegenstueck zu AvibeNavHistBack(). */
BOOL AvibeNavHistForward(struct AvibeNavHist *h, const struct AvibeNavPlace *cur,
                         struct AvibeNavPlace *out);

#endif
