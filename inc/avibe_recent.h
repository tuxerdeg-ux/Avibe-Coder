#ifndef AVIBE_RECENT_H
#define AVIBE_RECENT_H

/*
 * Listen "Zuletzt geoeffnet" fuer Dateien und Projektordner. Gespeichert in
 * ENVARC:AvibeCoder.recent (Zeilen "F|Pfad" und "P|Pfad", neueste zuerst).
 */

#include <exec/types.h>
#include <libraries/mui.h>

#define AVIBE_RECENT_MAX      10
#define AVIBE_RECENT_PATHLEN  320
#define AVIBE_RECENT_FILE_ID  "ENVARC:AvibeCoder.recent"

/* ReturnIDs der Menueeintraege: Datei n = FIRST + n, Projekt n = PROJECT + n. */
#define AVIBE_MENU_RECENT_FILE     80
#define AVIBE_MENU_RECENT_PROJECT  90

void AvibeRecentLoad(void);
void AvibeRecentAddFile(CONST_STRPTR path);
void AvibeRecentAddProject(CONST_STRPTR dir);

/* Pfad des Eintrags n (0 = neuester) oder NULL. */
CONST_STRPTR AvibeRecentFile(ULONG n);
CONST_STRPTR AvibeRecentProject(ULONG n);

/* Menueeintrag n anlegen (Titel = Platzhalter, bis RefreshMenu ihn setzt). */
Object *AvibeRecentCreateItem(BOOL project, ULONG n);

/* Titel und Sperrzustand aller Eintraege im Menuestreifen nachfuehren, wenn
   sich die Listen geaendert haben (billig, wenn nicht). */
void AvibeRecentRefreshMenu(Object *menustrip);

/* Reine Hilfsfunktion (getestet): Pfad zu Menuetitel kuerzen. */
void AvibeRecentTitle(char *out, ULONG size, CONST_STRPTR path, ULONG maxChars);

/* Reine Listenfunktion (getestet): path nach vorn, Duplikate entfernen. */
void AvibeRecentInsert(char list[][AVIBE_RECENT_PATHLEN], ULONG max,
                       CONST_STRPTR path);

#endif
