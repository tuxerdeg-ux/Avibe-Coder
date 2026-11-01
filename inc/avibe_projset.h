#ifndef AVIBE_PROJSET_H
#define AVIBE_PROJSET_H

/*
 * Fenster "Projekteinstellungen" (Menue Projekt): Name, Make-Befehl,
 * Zielname, Compiler, Standard-Optionen, Compiler-Optionen und
 * Linker-Optionen des offenen Projekts; geschrieben wird Avibe.project.
 */

#include <exec/types.h>
#include <libraries/mui.h>

#include "avibe_project.h"

#define AVIBE_ID_PROJSET_OK      382
#define AVIBE_ID_PROJSET_CANCEL  383

struct AvibeProjSet
{
    Object *app;
    Object *window;
    Object *name, *make, *target, *compiler, *stdflags, *cflags, *ldflags;
};

void AvibeProjSetInit(struct AvibeProjSet *ps);
Object *AvibeProjSetCreate(struct AvibeProjSet *ps);
void AvibeProjSetAttach(struct AvibeProjSet *ps, Object *app);

/* Fenster mit den Werten des Projekts oeffnen (Hinweis, wenn keins offen ist). */
void AvibeProjSetShow(struct AvibeProjSet *ps, struct AvibeProject *project);

/* ReturnID des Fensters; TRUE, wenn sie dazugehoerte. */
BOOL AvibeProjSetHandle(struct AvibeProjSet *ps, struct AvibeProject *project,
                        LONG returnID);

#endif
