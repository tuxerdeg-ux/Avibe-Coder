#ifndef AVIBE_PROJECT_H
#define AVIBE_PROJECT_H

/*
 * Projektbaum (linke Seitenleiste) und Projektordner.
 *
 * Ein Projekt ist ein Ordner auf der Platte. Der Baum zeigt seine
 * Unterordner und Dateien (Ordner zuerst, dann alphabetisch; "*.info" bleibt
 * ausgeblendet). Ein Doppelklick auf eine Datei oeffnet sie im Editor. Im
 * Ordner kann eine Projektdatei "Avibe.project" liegen (Name und
 * Make-Befehl, siehe avibe_projectfile.h); der Name steht dann an der Wurzel
 * des Baums, sonst der Ordnername.
 *
 * Der zuletzt benutzte Projektordner steht in ENVARC:AvibeCoder.prefs
 * (Schluessel projectdir) und wird beim Start wieder geoeffnet. Gesetzt wird
 * er ueber das Menue Projekt oder die Einstellungsseite "Development".
 */

#include <exec/types.h>
#include <libraries/mui.h>

#include "avibe_projectfile.h"

struct AvibeWorkspace;

#define AVIBE_ID_PROJECT_JUMP     340   /* Doppelklick im Baum */
#define AVIBE_PROJECT_PATHLEN     320
#define AVIBE_PROJECT_MAX_ENTRIES 4000UL
#define AVIBE_PROJECT_MAX_DEPTH   8
#define AVIBE_PROJECT_MAX_PER_FOLDER 2000UL  /* mehr Eintraege je Ordner werden nicht gelesen */

struct AvibeProject
{
    Object *tree;                       /* NListtree */
    Object *treeView;                   /* NListview darum */
    Object *app;
    Object *contextMenu;                /* Kontextmenue des Baums (Rechtsklick) */

    char dir[AVIBE_PROJECT_PATHLEN];    /* leer = kein Projekt */
    struct AvibeProjectInfo info;       /* aus der Projektdatei */
    BOOL haveFile;                      /* Projektdatei gefunden */

    char **paths;                       /* Eintrag n gehoert zum Knoten mit User n+1 */
    BOOL *isDir;
    APTR *nodes;                        /* Knotenzeiger zu Eintrag n (tn_User bleibt 0) */
    ULONG count;
    BOOL truncated;                     /* mehr Eintraege, als der Baum zeigt */
};

/* tree und treeView stammen aus dem Layout (AvibeCreateEditorLayout). */
void AvibeProjectInit(struct AvibeProject *project);

/* Kontextmenue (Rechtsklick) fuer den Baum einrichten: Neue Datei, Neuer
   Ordner, Umbenennen, Loeschen, Aktualisieren; das eigene NList-Menue ist
   dann abgeschaltet. Nach AvibeProjectAttach() aufrufen. */
void AvibeProjectCreateContextMenu(struct AvibeProject *project);

/* Doppelklick-Benachrichtigung einrichten. */
void AvibeProjectAttach(struct AvibeProject *project, Object *app);

/* Ordner als Projekt oeffnen (Projektdatei lesen, Baum aufbauen). FALSE,
   wenn der Ordner nicht gelesen werden kann; ein bisheriges Projekt bleibt
   dann unveraendert. */
BOOL AvibeProjectOpen(struct AvibeProject *project, CONST_STRPTR dir);

/* Baum neu einlesen (gleicher Ordner, Projektdatei neu lesen). */
BOOL AvibeProjectRefresh(struct AvibeProject *project);

/* Projekt schliessen: Baum leeren, Ordner vergessen. */
void AvibeProjectClose(struct AvibeProject *project);

/* Name, Make-Befehl, Compiler und Standardoptionen aus edited uebernehmen und
   in die Projektdatei schreiben (nur wenn sich etwas aendert; ohne Projekt
   passiert nichts; type, target, cflags, ldflags bleiben). FALSE bei einem
   Schreibfehler. */
BOOL AvibeProjectSetInfo(struct AvibeProject *project,
                         const struct AvibeProjectInfo *edited);

/* Wie AvibeProjectSetInfo, aber mit Zielname, CFLAGS und LDFLAGS
   (Projekteinstellungen-Fenster). Schreibt Avibe.project. */
BOOL AvibeProjectSetFullInfo(struct AvibeProject *project,
                             const struct AvibeProjectInfo *edited);

/* Doppelklick bearbeiten; TRUE, wenn returnID zum Baum gehoerte. */
BOOL AvibeProjectHandle(struct AvibeProject *project, struct AvibeWorkspace *ws,
                        LONG returnID);

/* Der im Baum gewaehlte Eintrag (Pfad, Ordner oder Datei). FALSE bei Wurzel
   oder ohne Auswahl. */
BOOL AvibeProjectActiveEntry(struct AvibeProject *project, char *path,
                             ULONG size, BOOL *isDir);

/* Ordnerauswahl (Dateidialog nur fuer Ordner); FALSE bei Abbruch. */
BOOL AvibeProjectChooseFolder(Object *app, Object *window, CONST_STRPTR initial,
                              char *out, ULONG size);

void AvibeProjectFree(struct AvibeProject *project);

/* Makefile aus src/ neu schreiben (siehe avibe_project.c). */
BOOL AvibeProjectWriteMakefile(CONST_STRPTR dir,
                               const struct AvibeProjectInfo *info);

/* Ergebnis des Durchsuchens eines importierten Ordners (siehe
   AvibeProjectScanImport). */
#define AVIBE_IMPORT_MAX_SOURCES 400
#define AVIBE_IMPORT_MAX_DIRS    100
#define AVIBE_IMPORT_PATHLEN     120
#define AVIBE_IMPORT_MAX_DEPTH   6

struct AvibeImportScan
{
    char (*sources)[AVIBE_IMPORT_PATHLEN];  /* relative Pfade der *.c, sortiert */
    char (*incDirs)[AVIBE_IMPORT_PATHLEN];  /* Ordner mit *.h; "." fuer den Projektordner */
    ULONG sourceCount;
    ULONG incCount;
    ULONG skipped;       /* Namen, die nicht ins Makefile passen */
    BOOL truncated;      /* Obergrenzen erreicht */
    const char *exclude; /* Liste auszulassender Ordner/Dateien (nur lesen) */
    BOOL collectSuggest; /* vom Aufrufer gesetzt: Kandidaten sammeln statt durchsuchen (nur im Importdialog) */
    ULONG excluded;      /* wegen exclude ausgelassene Ordner und Dateien */
    char suggest[AVIBE_PROJECT_FLAGSLEN];  /* Kandidaten (tests, docs ...), durch Komma getrennt */
};

/* Speicher fuer scan anlegen/freigeben. */
BOOL AvibeImportScanAlloc(struct AvibeImportScan *scan);
void AvibeImportScanFree(struct AvibeImportScan *scan);

/* Ordner rekursiv (bis Tiefe 6) nach *.c und *.h durchsuchen; exclude (kann
   NULL sein) nennt auszulassende Pfade. Ordner wie tests oder docs, die nicht
   in exclude stehen, aber als Kandidat gelten, werden bei gesetztem
   collectSuggest nicht durchsucht,
   sondern in scan->suggest gesammelt. */
void AvibeProjectScanImport(CONST_STRPTR dir, CONST_STRPTR exclude,
                            struct AvibeImportScan *scan);

/* TRUE, wenn die Datei (oder der Ordner) existiert. */
BOOL AvibeProjectFileExists(CONST_STRPTR path);

#endif /* AVIBE_PROJECT_H */
