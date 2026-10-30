#ifndef AVIBE_FINDALL_H
#define AVIBE_FINDALL_H

/*
 * Suchen und Ersetzen ueber mehrere Dokumente und Dateien.
 *
 * Das Fenster (Menue Suchen > Suchen und Ersetzen...) ersetzt den frueheren
 * Dialog fuer das aktuelle Dokument. Bereich: "Aktuelles Dokument", "Offene
 * Dokumente", "Dateien auf Platte" (Ordner per Dateidialog, Dateimuster,
 * Unterordner) oder "Projektordner" (der geoeffnete Projektordner samt allen
 * Unterordnern; *.info, *.o, *.d, *.bak und build.log werden uebersprungen). Die Treffer erscheinen im Reiter "Ausgaben"; ein Doppelklick
 * springt zum Treffer. "Alle ersetzen" fragt vorher nach und meldet die Zahl
 * der Ersetzungen. Offene Dokumente werden ueber den Editor ersetzt
 * (rueckgaengig machbar), Dateien auf Platte direkt (mit .bak-Kopie).
 */

#include <exec/types.h>
#include <libraries/mui.h>

#define AVIBE_FINDALL_SCOPE_PROJECT 3   /* Bereich "Projektordner" */

struct AvibeWorkspace;

#define AVIBE_ID_FINDALL_SEARCH  310
#define AVIBE_ID_FINDALL_REPLACE 311
#define AVIBE_ID_FINDALL_CLOSE   312
#define AVIBE_ID_FINDALL_JUMP    313

#define AVIBE_FINDALL_MAXHITS    5000
#define AVIBE_FINDALL_PATHLEN    320
#define AVIBE_FINDALL_LABELLEN   220

struct AvibeFindHit
{
    LONG slot;                       /* Slot eines offenen Dokuments, sonst -1 */
    LONG line;                       /* 1-basiert */
    LONG col;                        /* 1-basiert */
    char path[AVIBE_FINDALL_PATHLEN];
    char label[AVIBE_FINDALL_LABELLEN]; /* Anzeigezeile der Trefferliste */
};

struct AvibeFindAll
{
    Object *app;
    Object *window;
    Object *findString;
    Object *replaceString;
    Object *scopeRadio;
    Object *folderString;
    Object *patternString;
    Object *caseCheck;
    Object *subdirCheck;
    Object *modeRadio;           /* Normal / Regex / DOS-Muster */
    Object *backupCheck;
    Object *resultList;
    Object *summaryText;
    Object *bottomPages;             /* Register "Ausgabe" (vom Layout gesetzt) */
    struct AvibeFindHit *hits;
    ULONG hitCount;
    BOOL truncated;
    char summary[200];
    char projectDir[AVIBE_FINDALL_PATHLEN];   /* Projektordner fuer den Bereich "Projektordner" */
};

BOOL AvibeFindAllInit(struct AvibeFindAll *fa);

/* Trefferliste fuer den Reiter "Ausgaben". */
Object *AvibeFindAllCreateResults(struct AvibeFindAll *fa);

/* Suchfenster; nach dem Anlegen der Anwendung mit OM_ADDMEMBER anfuegen. */
Object *AvibeFindAllCreateWindow(struct AvibeFindAll *fa);

/* Benachrichtigungen verdrahten (Knoepfe, Fenster, Doppelklick). */
void AvibeFindAllAttach(struct AvibeFindAll *fa, Object *app);

/* Fenster oeffnen (Ordner mit dem Ordner des aktiven Dokuments vorbelegen). */
void AvibeFindAllShow(struct AvibeFindAll *fa, struct AvibeWorkspace *ws);

/* Projektordner merken (leer = kein Projekt); vor AvibeFindAllShow() setzen. */
void AvibeFindAllSetProjectDir(struct AvibeFindAll *fa, CONST_STRPTR dir);

/* Fenster oeffnen und den Bereich "Projektordner" vorwaehlen. */
void AvibeFindAllShowProject(struct AvibeFindAll *fa, struct AvibeWorkspace *ws);

/* Bearbeitet eine ReturnID; TRUE, wenn sie zur Funktion gehoerte. */
BOOL AvibeFindAllHandle(struct AvibeFindAll *fa, struct AvibeWorkspace *ws,
                        LONG returnID);

void AvibeFindAllFree(struct AvibeFindAll *fa);

#endif /* AVIBE_FINDALL_H */
