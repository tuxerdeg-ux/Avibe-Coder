#ifndef AVIBE_SETUP_H
#define AVIBE_SETUP_H

#include <exec/types.h>
#include <exec/libraries.h>
#include <interfaces/intuition.h>
#include <interfaces/muimaster.h>

extern struct Library *IntuitionBase;
extern struct IntuitionIFace *IIntuition;
extern struct Library *MUIMasterBase;
extern struct MUIMasterIFace *IMUIMaster;

enum AvibeSetupError
{
    AVIBE_SETUP_OK,
    AVIBE_SETUP_INTUITION_LIBRARY,
    AVIBE_SETUP_INTUITION_INTERFACE,
    AVIBE_SETUP_MUI_LIBRARY,
    AVIBE_SETUP_MUI_INTERFACE
};

enum AvibeSetupError AvibeSetupOpen(void);
void AvibeSetupClose(void);

#endif /* AVIBE_SETUP_H */
