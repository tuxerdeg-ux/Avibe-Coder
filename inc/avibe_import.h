#ifndef AVIBE_IMPORT_H
#define AVIBE_IMPORT_H

/*
 * Ordner importieren (Menue Projekt): macht einen vorhandenen Quellcode-Ordner
 * ohne Avibe.project zu einem Avibe-Projekt, ohne Dateien zu verschieben.
 *
 *   - Avibe.project wird angelegt (Name = Ordnername, Typ "import").
 *   - Ein vorhandenes fremdes Makefile wird zu Makefile.old umbenannt (ist
 *     der Name belegt: Makefile.old2 ... Makefile.old9); ein frueheres
 *     Avibe-Makefile wird ersetzt.
 *   - Ein neues Makefile wird erzeugt: alle *.c im Ordner (bis Tiefe 6),
 *     alle Ordner mit *.h als Include-Pfade.
 *   - Im Ordner liegt danach Avibe-Import.log mit allem, was gemacht wurde.
 */

#include <exec/types.h>
#include <libraries/mui.h>

#define AVIBE_IMPORT_LOGFILE "Avibe-Import.log"

/*
 * Fragt nach und importiert den Ordner dir. TRUE, wenn importiert wurde (der
 * Aufrufer oeffnet ihn danach als Projekt); bei Abbruch oder Fehler FALSE
 * (Fehler meldet die Funktion selbst).
 */
BOOL AvibeImportFolder(Object *app, Object *window, CONST_STRPTR dir);

#endif
