/*
 * Tastenkuerzel und Hilfe (siehe avibe_help.h).
 */

#define __USE_INLINE__

#include <exec/types.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <libraries/mui.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <stdio.h>

#include "avibe_file.h"
#include "avibe_help.h"
#include "avibe_locale.h"
#include "avibe_msg.h"
#include "avibe_ui_state.h"

void AvibeHelpShowShortcuts(struct AvibeLookup *lk)
{
    AvibeLookupShowText(lk, MSG(MSG_SHORTCUTS_TITLE), MSG(MSG_SHORTCUTS_TEXT));
}

BOOL AvibeHelpGuidePath(const char *name, char *path, ULONG size)
{
    snprintf(path, size, "%s/%s/%s", AVIBE_HELP_DIR,
             AvibeLocaleIsGerman() ? "deutsch" : "english", name);
    if (AvibeFileExists(path))
        return TRUE;

    /* Rueckfall: die jeweils andere Sprache. */
    snprintf(path, size, "%s/%s/%s", AVIBE_HELP_DIR,
             AvibeLocaleIsGerman() ? "english" : "deutsch", name);
    return AvibeFileExists(path);
}

void AvibeHelpOpenGuide(Object *app, Object *window)
{
    char guide[160];
    char full[256];
    char command[320];
    char message[260];
    BPTR in, out;

    if (!AvibeHelpGuidePath(AVIBE_HELP_GUIDE_NAME, guide, sizeof(guide)))
    {
        snprintf(message, sizeof(message), MSG(MSG_HELP_NOT_FOUND),
                 AVIBE_HELP_DIR "/" AVIBE_HELP_GUIDE_NAME);
        AvibeUiShowMessage(app, window, MSG(MSG_HELP_TITLE), message);
        return;
    }

    /*
     * PROGDIR: gilt im neu gestarteten Multiview fuer dessen eigenen Ordner,
     * deshalb den Pfad vorher in einen vollstaendigen Namen aufloesen.
     */
    {
        BPTR lock = Lock(guide, SHARED_LOCK);

        full[0] = '\0';
        if (lock != 0)
        {
            if (!NameFromLock(lock, full, sizeof(full)))
                full[0] = '\0';
            UnLock(lock);
        }
        if (full[0] == '\0')
            snprintf(full, sizeof(full), "%s", guide);
    }

    snprintf(command, sizeof(command), "Multiview \"%s\"", full);
    in = Open("NIL:", MODE_OLDFILE);
    out = Open("NIL:", MODE_NEWFILE);
    if (SystemTags(command, SYS_Input, in, SYS_Output, out, SYS_Asynch, TRUE,
                   TAG_DONE) == -1)
    {
        if (in != 0)
            Close(in);
        if (out != 0)
            Close(out);
    }
}
