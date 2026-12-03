/*
 * Avibe Coder - Positionsverlauf (siehe avibe_navhist.h)
 */
#include <string.h>

#include "avibe_navhist.h"

static BOOL SamePlace(const struct AvibeNavPlace *a, const struct AvibeNavPlace *b)
{
    return a->line == b->line && strcmp(a->path, b->path) == 0;
}

static void Append(struct AvibeNavPlace *stack, ULONG *count,
                   const struct AvibeNavPlace *place)
{
    if (*count >= AVIBE_NAV_MAX)
    {
        memmove(&stack[0], &stack[1], sizeof(stack[0]) * (AVIBE_NAV_MAX - 1));
        *count = AVIBE_NAV_MAX - 1;
    }
    stack[*count] = *place;
    (*count)++;
}

/* Legt 'place' oben auf den Stapel, ausser er ist leer oder die Stelle liegt dort schon. */
static void PushUnique(struct AvibeNavPlace *stack, ULONG *count,
                       const struct AvibeNavPlace *place)
{
    if (place == NULL || place->path[0] == '\0')
        return;
    if (*count > 0 && SamePlace(&stack[*count - 1], place))
        return;
    Append(stack, count, place);
}

void AvibeNavHistInit(struct AvibeNavHist *h)
{
    h->backCount = 0;
    h->fwdCount = 0;
}

void AvibeNavHistPush(struct AvibeNavHist *h, const struct AvibeNavPlace *place)
{
    if (place == NULL || place->path[0] == '\0')
        return;
    PushUnique(h->back, &h->backCount, place);
    h->fwdCount = 0;
}

/* Holt die oberste Stelle von 'from', die nicht 'cur' ist (gleiche Stelle ueberspringen). */
static BOOL Take(struct AvibeNavPlace *from, ULONG *fromCount,
                 struct AvibeNavPlace *to, ULONG *toCount,
                 const struct AvibeNavPlace *cur, struct AvibeNavPlace *out)
{
    while (*fromCount > 0 && cur != NULL &&
           SamePlace(&from[*fromCount - 1], cur))
        (*fromCount)--;
    if (*fromCount == 0)
        return FALSE;

    *out = from[*fromCount - 1];
    (*fromCount)--;
    PushUnique(to, toCount, cur);
    return TRUE;
}

BOOL AvibeNavHistBack(struct AvibeNavHist *h, const struct AvibeNavPlace *cur,
                      struct AvibeNavPlace *out)
{
    return Take(h->back, &h->backCount, h->fwd, &h->fwdCount, cur, out);
}

BOOL AvibeNavHistForward(struct AvibeNavHist *h, const struct AvibeNavPlace *cur,
                         struct AvibeNavPlace *out)
{
    return Take(h->fwd, &h->fwdCount, h->back, &h->backCount, cur, out);
}
