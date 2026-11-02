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

void AvibeHelpOpenGuide(Object *app, Object *window)
{
    char command[160];
    char message[200];
    BPTR in, out;

    if (!AvibeFileExists(AVIBE_HELP_GUIDE))
    {
        snprintf(message, sizeof(message), MSG(MSG_HELP_NOT_FOUND), AVIBE_HELP_GUIDE);
        AvibeUiShowMessage(app, window, MSG(MSG_HELP_TITLE), message);
        return;
    }

    snprintf(command, sizeof(command), "Multiview \"%s\"", AVIBE_HELP_GUIDE);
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
