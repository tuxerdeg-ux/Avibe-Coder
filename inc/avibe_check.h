#ifndef AVIBE_CHECK_H
#define AVIBE_CHECK_H

/*
 * Pruefung der benoetigten MUI-Klassen vor dem eigentlichen Start. Sind alle
 * vorhanden, kehrt die Funktion ohne Anzeige mit TRUE zurueck. Fehlt etwas,
 * erscheint ein Fenster, das aufzaehlt, was fehlt und was nachzuinstallieren
 * ist; die Funktion liefert dann FALSE und das Programm beendet sich.
 *
 * Voraussetzung: muimaster.library ist geoeffnet (AvibeSetupOpen()).
 */

#include <exec/types.h>

BOOL AvibeCheckClasses(void);

#endif /* AVIBE_CHECK_H */
