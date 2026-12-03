/*
 * Avibe Coder - Zurueck / Vorwaerts zwischen besuchten Stellen
 *
 * Anbindung des Positionsverlaufs (avibe_navhist.h) an Editor und Reiter.
 * Vor jedem Sprung ruft die Stelle, die springt, AvibeNavRemember() auf;
 * Menue Bearbeiten > "Zurueck" (Amiga-U) und "Vorwaerts" (Amiga-I) kehren
 * zu den gemerkten Stellen zurueck.
 */
#ifndef AVIBE_NAV_H
#define AVIBE_NAV_H

#include <exec/types.h>

struct AvibeWorkspace;

/* Setzt den Verlauf zurueck (beim Start). */
void AvibeNavReset(void);

/* Merkt die aktuelle Stelle (Datei, Zeile, Spalte) des aktiven Dokuments.
   Unbenannte Dokumente werden nicht gemerkt. */
void AvibeNavRemember(struct AvibeWorkspace *ws);

/* Springt zur vorigen / naechsten gemerkten Stelle. FALSE, wenn keine da ist. */
BOOL AvibeNavBack(struct AvibeWorkspace *ws);
BOOL AvibeNavForward(struct AvibeWorkspace *ws);

#endif
