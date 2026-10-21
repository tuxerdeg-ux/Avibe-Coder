/*
 * avibe.library - Obtain und Release des Interfaces "main"
 * Copyright 2026 Christian Foltin
 */

#include <exec/types.h>
#include <exec/interfaces.h>
#include <interfaces/avibe.h>

/* Referenzzaehler des Interfaces (wie im SDK-Muster fuer Bibliotheken). */
ULONG _avibe_Obtain(struct AvibeIFace *Self)
{
    return Self->Data.RefCount++;
}

ULONG _avibe_Release(struct AvibeIFace *Self)
{
    return Self->Data.RefCount--;
}
