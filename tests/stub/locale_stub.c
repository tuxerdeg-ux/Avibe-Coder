/* Host-Ersatz fuer src/avibe_locale.c: liefert nur die eingebauten englischen Texte. */
#include <exec/types.h>
#include "avibe_msg.h"
#include "avibe_locale.h"

CONST_STRPTR AvibeMsg(ULONG id)
{
    ULONG i;
    for (i = 0; i < AVIBE_MSG_COUNT; i++)
        if (AvibeMsgTable[i].id == id)
            return AvibeMsgTable[i].text;
    return "";
}

BOOL AvibeLocaleIsGerman(void)
{
    return FALSE;
}
