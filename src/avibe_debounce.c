#define __USE_INLINE__

#include <exec/io.h>
#include <exec/ports.h>
#include <exec/exectags.h>
#include <devices/timer.h>

#include <proto/exec.h>

#include "avibe_debounce.h"

BOOL AvibeDebounceOpen(struct AvibeDebounce *debounce)
{
    if (debounce == NULL)
        return FALSE;

    debounce->port = NULL;
    debounce->request = NULL;
    debounce->active = FALSE;

    debounce->port = (struct MsgPort *)AllocSysObjectTags(ASOT_PORT,
                                                           TAG_DONE);
    if (debounce->port == NULL)
        return FALSE;

    debounce->request = (struct TimeRequest *)AllocSysObjectTags(
        ASOT_IOREQUEST, ASOIOR_ReplyPort, debounce->port, TAG_DONE);
    if (debounce->request == NULL)
    {
        FreeSysObject(ASOT_PORT, debounce->port);
        debounce->port = NULL;
        return FALSE;
    }

    if (OpenDevice(TIMERNAME, UNIT_MICROHZ,
                   (struct IORequest *)debounce->request, 0) != 0)
    {
        FreeSysObject(ASOT_IOREQUEST, debounce->request);
        FreeSysObject(ASOT_PORT, debounce->port);
        debounce->request = NULL;
        debounce->port = NULL;
        return FALSE;
    }

    return TRUE;
}

void AvibeDebounceCancel(struct AvibeDebounce *debounce)
{
    if (debounce == NULL || debounce->request == NULL || !debounce->active)
        return;

    if (CheckIO((struct IORequest *)debounce->request) == NULL)
        AbortIO((struct IORequest *)debounce->request);
    WaitIO((struct IORequest *)debounce->request);
    debounce->active = FALSE;
}

void AvibeDebounceRestart(struct AvibeDebounce *debounce, ULONG microseconds)
{
    if (debounce == NULL || debounce->request == NULL)
        return;

    AvibeDebounceCancel(debounce);
    debounce->request->Request.io_Command = TR_ADDREQUEST;
    debounce->request->Time.Seconds = 0;
    debounce->request->Time.Microseconds = microseconds;
    SendIO((struct IORequest *)debounce->request);
    debounce->active = TRUE;
}

BOOL AvibeDebounceElapsed(struct AvibeDebounce *debounce, ULONG signals)
{
    if (debounce == NULL || debounce->port == NULL ||
        debounce->request == NULL || !debounce->active ||
        (signals & (1UL << debounce->port->mp_SigBit)) == 0)
        return FALSE;

    if (CheckIO((struct IORequest *)debounce->request) == NULL)
        return FALSE;

    WaitIO((struct IORequest *)debounce->request);
    debounce->active = FALSE;
    return TRUE;
}

ULONG AvibeDebounceSignalMask(const struct AvibeDebounce *debounce)
{
    if (debounce == NULL || debounce->port == NULL)
        return 0;

    return 1UL << debounce->port->mp_SigBit;
}

void AvibeDebounceClose(struct AvibeDebounce *debounce)
{
    if (debounce == NULL)
        return;

    AvibeDebounceCancel(debounce);
    if (debounce->request != NULL)
    {
        CloseDevice((struct IORequest *)debounce->request);
        FreeSysObject(ASOT_IOREQUEST, debounce->request);
        debounce->request = NULL;
    }
    if (debounce->port != NULL)
    {
        FreeSysObject(ASOT_PORT, debounce->port);
        debounce->port = NULL;
    }
}