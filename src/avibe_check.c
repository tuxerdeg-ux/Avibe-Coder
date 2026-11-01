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
#include "avibe_locale.h"
#include "avibe_msg.h"

/*
 * MUI_GetClass()/MUI_FreeClass() sind im SDK als veraltet markiert, sind aber
 * der einfachste Weg, eine Klasse nur auf Vorhandensein zu pruefen, ohne ein
 * Objekt anzulegen. Die Warnungen werden deshalb lokal unterdrueckt.
 */
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"

struct AvibeRequiredClass
{
    CONST_STRPTR name;       /* z.B. "NList.mcc" */
    ULONG hintId;            /* Text-ID: was zu tun ist, wenn die Klasse fehlt */
};

static const struct AvibeRequiredClass requiredClasses[] =
{
    { "AvibeEditor.mcc", MSG_IS_PART_OF_THE_AVIBE },
    { "NList.mcc",       MSG_INSTALL_THE_PACKAGE_MCC_NLIST },
    { "NListview.mcc",   MSG_IS_PART_OF_THE_PACKAGE },
    { "NListtree.mcc",   MSG_IS_PART_OF_THE_PACKAGE_2 },
    { "TheBar.mcc",      MSG_INSTALL_THE_PACKAGE_MCC_THEBAR },
    { "TheBarVirt.mcc",  MSG_INSTALL_THE_PACKAGE_MCC_THEBAR },
    { NULL, 0 }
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
            used = (ULONG)snprintf(message, sizeof(message), "%s",
                                   MSG(MSG_AVIBE_CODER_CANNOT_START_MUI));
        if (used < sizeof(message))
            used += (ULONG)snprintf(message + used, sizeof(message) - used,
                                    "  %s\n    -> %s\n",
                                    requiredClasses[i].name,
                                    MSG(requiredClasses[i].hintId));
        missing++;
    }

    if (missing == 0)
        return TRUE;

    if (used < sizeof(message))
        snprintf(message + used, sizeof(message) - used, "%s",
                 MSG(MSG_PLEASE_RESTART_AVIBE_CODER_AFTER));

    {
        struct EasyStruct request =
        {
            sizeof(struct EasyStruct),
            0,
            (STRPTR)MSG(MSG_AVIBE_CODER_CLASSES_MISSING),
            (STRPTR)"%s",
            (STRPTR)MSG(MSG_OK),
            NULL,
            NULL
        };
        ULONG args[1];

        args[0] = (ULONG)(APTR)message;
        EasyRequestArgs(NULL, &request, NULL, args);
    }
    return FALSE;
}
