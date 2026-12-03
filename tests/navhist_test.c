/* Test des Positionsverlaufs:
 *   gcc -Wall -Wextra -Itests/stub -Iinc -o /tmp/navhist tests/navhist_test.c src/avibe_navhist.c && /tmp/navhist */
#include <stdio.h>
#include <string.h>

#include "avibe_navhist.h"

static int fails;
static struct AvibeNavHist h;

static void P(struct AvibeNavPlace *p, const char *path, ULONG line)
{
    memset(p, 0, sizeof(*p));
    snprintf(p->path, sizeof(p->path), "%s", path);
    p->line = line;
    p->column = 0;
}

static void Check(int ok, const char *what)
{
    if (!ok)
    {
        printf("FEHLER: %s\n", what);
        fails++;
    }
}

int main(void)
{
    struct AvibeNavPlace a, b, c, cur, out;
    ULONG i;

    AvibeNavHistInit(&h);
    P(&cur, "a.c", 10);
    Check(!AvibeNavHistBack(&h, &cur, &out), "leer: Zurueck liefert FALSE");
    Check(!AvibeNavHistForward(&h, &cur, &out), "leer: Vorwaerts liefert FALSE");

    /* a.c:10 -> Sprung nach b.h:5 -> Sprung nach c.h:7 */
    P(&a, "a.c", 10); P(&b, "b.h", 5); P(&c, "c.h", 7);
    AvibeNavHistPush(&h, &a);
    AvibeNavHistPush(&h, &b);

    Check(AvibeNavHistBack(&h, &c, &out) && strcmp(out.path, "b.h") == 0 && out.line == 5,
          "Zurueck 1: b.h:5");
    Check(AvibeNavHistBack(&h, &b, &out) && strcmp(out.path, "a.c") == 0 && out.line == 10,
          "Zurueck 2: a.c:10");
    Check(!AvibeNavHistBack(&h, &a, &out), "Zurueck 3: nichts mehr");
    Check(AvibeNavHistForward(&h, &a, &out) && strcmp(out.path, "b.h") == 0,
          "Vorwaerts 1: b.h");
    Check(AvibeNavHistForward(&h, &b, &out) && strcmp(out.path, "c.h") == 0 && out.line == 7,
          "Vorwaerts 2: c.h:7");
    Check(!AvibeNavHistForward(&h, &c, &out), "Vorwaerts 3: nichts mehr");

    /* Ein neuer Sprung loescht den Vorwaerts-Stapel. */
    AvibeNavHistBack(&h, &c, &out);                 /* jetzt bei b.h, Vorwaerts hat c.h */
    P(&cur, "d.c", 1);
    AvibeNavHistPush(&h, &out);
    Check(h.fwdCount == 0, "neuer Sprung leert Vorwaerts");

    /* Doppelte Stelle und leerer Pfad werden ignoriert. */
    AvibeNavHistInit(&h);
    AvibeNavHistPush(&h, &a);
    AvibeNavHistPush(&h, &a);
    P(&cur, "", 3);
    AvibeNavHistPush(&h, &cur);
    Check(h.backCount == 1, "Duplikat und leerer Pfad ignoriert");

    /* Zurueck ueberspringt die aktuelle Stelle, wenn sie oben liegt. */
    Check(AvibeNavHistBack(&h, &a, &out) == FALSE, "Zurueck von der gleichen Stelle: leer");
    AvibeNavHistInit(&h);
    AvibeNavHistPush(&h, &a);
    AvibeNavHistPush(&h, &b);
    Check(AvibeNavHistBack(&h, &b, &out) && strcmp(out.path, "a.c") == 0,
          "Zurueck ueberspringt die aktuelle Stelle");

    /* Zurueck ohne aktuelle Stelle (unbenanntes Dokument). */
    AvibeNavHistInit(&h);
    AvibeNavHistPush(&h, &a);
    Check(AvibeNavHistBack(&h, NULL, &out) && h.fwdCount == 0, "cur = NULL");

    /* Obergrenze: die aeltesten Stellen fallen weg. */
    AvibeNavHistInit(&h);
    for (i = 1; i <= AVIBE_NAV_MAX + 10; i++)
    {
        P(&cur, "x.c", i);
        AvibeNavHistPush(&h, &cur);
    }
    Check(h.backCount == AVIBE_NAV_MAX, "Obergrenze");
    Check(h.back[0].line == 11 && h.back[AVIBE_NAV_MAX - 1].line == AVIBE_NAV_MAX + 10,
          "aelteste Stellen fallen weg");

    printf(fails ? "%d Fehler\n" : "alle Pruefungen bestanden\n", fails);
    return fails != 0;
}
