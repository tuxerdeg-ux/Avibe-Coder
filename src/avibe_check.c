#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <stdio.h>
#include <string.h>

#include "avibe_check.h"
#include "avibe_log.h"

/*
 * MUI_GetClass()/MUI_FreeClass() sind im SDK als veraltet markiert, sind aber
 * der einfachste Weg, eine Klasse nur auf Vorhandensein zu pruefen, ohne ein
 * Objekt anzulegen. Die Warnungen werden deshalb lokal unterdrueckt.
 */
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"

struct AvibeRequiredClass
{
    CONST_STRPTR name;       /* z.B. "NList.mcc" */
    CONST_STRPTR hint;       /* was zu tun ist, wenn die Klasse fehlt */
};

static const struct AvibeRequiredClass requiredClasses[] =
{
    { "AvibeEditor.mcc",
      "liegt dem Avibe-Archiv bei: nach MUI:Libs/MUI/ kopieren" },
    { "NList.mcc",
      "Paket MCC_NList (OS4Depot) installieren" },
    { "NListview.mcc",
      "gehoert zum Paket MCC_NList" },
    { "NListtree.mcc",
      "gehoert zum Paket MCC_NListtree (OS4Depot)" },
    { NULL, NULL }
};

BOOL AvibeCheckClasses(void)
{
    char message[1024];
    ULONG used = 0;
    ULONG missing = 0;
    ULONG i;

    for (i = 0; requiredClasses[i].name != NULL; i++)
    {
        /* MUI_GetClass() laedt die Klasse und liefert NULL, wenn sie fehlt. */
        struct IClass *cl = MUI_GetClass(requiredClasses[i].name);

        if (cl != NULL)
        {
            MUI_FreeClass(cl);
            continue;
        }

        AVIBE_LOG("FEHLER: benoetigte MUI-Klasse fehlt\n");
#ifdef AVIBE_DEV
        AvibeLog(requiredClasses[i].name,
                 (ULONG)strlen(requiredClasses[i].name));
#endif
        AVIBE_LOG("\n");

        if (missing == 0)
            used = (ULONG)snprintf(message, sizeof(message),
                                   "Avibe Coder kann nicht starten.\n"
                                   "Es fehlen MUI-Klassen:\n\n");
        if (used < sizeof(message))
            used += (ULONG)snprintf(message + used, sizeof(message) - used,
                                    "  %s\n    -> %s\n",
                                    requiredClasses[i].name,
                                    requiredClasses[i].hint);
        missing++;
    }

    if (missing == 0)
        return TRUE;

    if (used < sizeof(message))
        snprintf(message + used, sizeof(message) - used,
                 "\nNach der Installation Avibe Coder erneut starten.\n"
                 "Die Klassen gehoeren nach MUI:Libs/MUI/ (oder in den\n"
                 "von MUI verwendeten Klassenordner).");

    {
        struct EasyStruct request =
        {
            sizeof(struct EasyStruct),
            0,
            "Avibe Coder: Klassen fehlen",
            "%s",
            "OK",
            NULL,
            NULL
        };
        ULONG args[1];

        args[0] = (ULONG)(APTR)message;
        EasyRequestArgs(NULL, &request, NULL, args);
    }
    return FALSE;
}
