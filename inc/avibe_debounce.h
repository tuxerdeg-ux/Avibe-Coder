#ifndef AVIBE_DEBOUNCE_H
#define AVIBE_DEBOUNCE_H

#include <exec/types.h>

struct MsgPort;
struct TimeRequest;

struct AvibeDebounce
{
    struct MsgPort *port;
    struct TimeRequest *request;
    BOOL active;
};

BOOL AvibeDebounceOpen(struct AvibeDebounce *debounce);
void AvibeDebounceRestart(struct AvibeDebounce *debounce, ULONG microseconds);
BOOL AvibeDebounceElapsed(struct AvibeDebounce *debounce, ULONG signals);
void AvibeDebounceCancel(struct AvibeDebounce *debounce);
ULONG AvibeDebounceSignalMask(const struct AvibeDebounce *debounce);
void AvibeDebounceClose(struct AvibeDebounce *debounce);

#endif /* AVIBE_DEBOUNCE_H */