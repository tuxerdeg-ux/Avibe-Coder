#ifndef AVIBE_HELP_H
#define AVIBE_HELP_H

/* Tastenkuerzel-Uebersicht und Hilfe (AmigaGuide). */

#include <exec/types.h>
#include <libraries/mui.h>

#include "avibe_lookup.h"

#define AVIBE_HELP_GUIDE "PROGDIR:Avibe.guide"

/* Uebersicht im Textfenster des Nachschlagens zeigen. */
void AvibeHelpShowShortcuts(struct AvibeLookup *lk);

/* AmigaGuide-Hilfe mit Multiview oeffnen (laeuft unabhaengig weiter). */
void AvibeHelpOpenGuide(Object *app, Object *window);

#endif
