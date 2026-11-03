#ifndef AVIBE_HELP_H
#define AVIBE_HELP_H

/* Tastenkuerzel-Uebersicht und Hilfe (AmigaGuide). */

#include <exec/types.h>
#include <libraries/mui.h>

#include "avibe_lookup.h"

/* Hilfedateien liegen in PROGDIR:Help/deutsch/ und PROGDIR:Help/english/. */
#define AVIBE_HELP_DIR "PROGDIR:Help"
#define AVIBE_HELP_GUIDE_NAME "Avibe.guide"

/* Uebersicht im Textfenster des Nachschlagens zeigen. */
void AvibeHelpShowShortcuts(struct AvibeLookup *lk);

/* Pfad der Hilfedatei <name> in der Sprache der Oberflaeche (sonst englisch). */
BOOL AvibeHelpGuidePath(const char *name, char *path, ULONG size);

/* AmigaGuide-Hilfe mit Multiview oeffnen (laeuft unabhaengig weiter). */
void AvibeHelpOpenGuide(Object *app, Object *window);

#endif
