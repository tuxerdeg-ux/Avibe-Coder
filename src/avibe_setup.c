#define __USE_INLINE__

#include <exec/types.h>
#include <exec/exec.h>
#include <libraries/mui.h>

#include <proto/exec.h>

#include "avibe_setup.h"

struct Library *IntuitionBase = NULL;
struct IntuitionIFace *IIntuition = NULL;
struct Library *MUIMasterBase = NULL;
struct MUIMasterIFace *IMUIMaster = NULL;

enum AvibeSetupError AvibeSetupOpen(void)
{
    IntuitionBase = OpenLibrary("intuition.library", 0);
    if (IntuitionBase == NULL)
        return AVIBE_SETUP_INTUITION_LIBRARY;

    IIntuition = (struct IntuitionIFace *)
        GetInterface(IntuitionBase, "main", 1, NULL);
    if (IIntuition == NULL)
        return AVIBE_SETUP_INTUITION_INTERFACE;

    MUIMasterBase = OpenLibrary(MUIMASTER_NAME, MUIMASTER_VMIN);
    if (MUIMasterBase == NULL)
        return AVIBE_SETUP_MUI_LIBRARY;

    IMUIMaster = (struct MUIMasterIFace *)
        GetInterface(MUIMasterBase, "main", 1, NULL);
    if (IMUIMaster == NULL)
        return AVIBE_SETUP_MUI_INTERFACE;

    return AVIBE_SETUP_OK;
}

void AvibeSetupClose(void)
{
    if (IMUIMaster != NULL)
    {
        DropInterface((struct Interface *)IMUIMaster);
        IMUIMaster = NULL;
    }

    if (MUIMasterBase != NULL)
    {
        CloseLibrary(MUIMasterBase);
        MUIMasterBase = NULL;
    }

    if (IIntuition != NULL)
    {
        DropInterface((struct Interface *)IIntuition);
        IIntuition = NULL;
    }

    if (IntuitionBase != NULL)
    {
        CloseLibrary(IntuitionBase);
        IntuitionBase = NULL;
    }
}
