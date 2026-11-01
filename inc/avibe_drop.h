#ifndef AVIBE_DROP_H
#define AVIBE_DROP_H

/*
 * Drag & Drop aus der Workbench (AppWindow): Dateien und Ordner, die auf das
 * Hauptfenster gezogen werden, landen in einer Warteschlange; die
 * Hauptschleife bekommt AVIBE_ID_DROP und holt sie mit AvibeDropNext().
 */

#include <exec/types.h>
#include <libraries/mui.h>

#define AVIBE_ID_DROP         384
#define AVIBE_DROP_PATHLEN    320
#define AVIBE_DROP_MAX        32

/* Fenster als AppWindow einrichten (nach dem Anlegen des Fensters). */
void AvibeDropAttach(Object *window);

/* Naechster abgelegter Pfad; isDir zeigt, ob es ein Ordner ist. FALSE, wenn leer. */
BOOL AvibeDropNext(char *path, ULONG size, BOOL *isDir);

#endif
