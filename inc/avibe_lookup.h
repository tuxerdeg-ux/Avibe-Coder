#ifndef AVIBE_LOOKUP_H
#define AVIBE_LOOKUP_H

/*
 * Nachschlagen unter AmigaOS: Sprung zur Definition (Projekt, dann SDK-Header),
 * AutoDoc-Text und Vervollstaendigung (Woerter der offenen Dokumente plus Namen
 * aus Projekt und SDK-Headern). Siehe avibe_defindex.h fuer die Namenssuche.
 *
 * Das SDK-Verzeichnis wird beim ersten Gebrauch gelesen (kann auf dem Amiga
 * einige Sekunden dauern, danach nur noch Speicherzugriffe). Ordner:
 * Einstellungen > Development "Include-Ordner" sowie, falls vorhanden,
 * SDK:Include/include_h, SDK:local/newlib/include und SDK:include. AutoDocs:
 * ENV:AvibeAutodocDir oder SDK:Documentation/AutoDocs und Verwandte.
 */

#include <exec/types.h>
#include <libraries/mui.h>

#include "avibe_defindex.h"
#include "avibe_project.h"
#include "avibe_workspace.h"

#define AVIBE_ID_INFO_CLOSE       385
#define AVIBE_ID_COMPLETE_PICK    386
#define AVIBE_ID_COMPLETE_CANCEL  387

#define AVIBE_COMPLETE_MAX 200

struct AvibeLookup
{
    Object *app;

    /* Textfenster (AutoDoc, Tastenkuerzel) */
    Object *infoWindow;
    Object *infoText;
    char *infoBuffer;

    /* Auswahl der Vervollstaendigung */
    Object *completeWindow;
    Object *completeList;
    char prefix[AVIBE_DEF_NAMELEN];
    Object *completeEditor;

    struct AvibeDefIndex sdk;
    BOOL sdkBuilt;
    struct AvibeDefIndex doc;
    BOOL docBuilt;
    char docDir[320];

    char lastWord[AVIBE_DEF_NAMELEN];   /* fuer das Weiterschalten bei Mehrfachtreffern */
    ULONG lastHit;
};

void AvibeLookupInit(struct AvibeLookup *lk);
Object *AvibeLookupCreateInfoWindow(struct AvibeLookup *lk);
Object *AvibeLookupCreateCompleteWindow(struct AvibeLookup *lk);
void AvibeLookupAttach(struct AvibeLookup *lk, Object *app);
void AvibeLookupFree(struct AvibeLookup *lk);

/* Text in einem schreibgeschuetzten Fenster zeigen (wird kopiert). */
void AvibeLookupShowText(struct AvibeLookup *lk, CONST_STRPTR title, CONST_STRPTR text);

/* Definition des Namens am Cursor: oeffnet die Datei und springt zur Zeile;
   bei mehreren Treffern schaltet jeder weitere Aufruf zum naechsten. */
void AvibeLookupDefinition(struct AvibeLookup *lk, struct AvibeWorkspace *ws,
                           struct AvibeProject *project);

/* AutoDoc-Eintrag des Namens am Cursor anzeigen. */
void AvibeLookupAutodoc(struct AvibeLookup *lk, struct AvibeWorkspace *ws);

/* Wort am Cursor vervollstaendigen (eindeutig: einsetzen, sonst Auswahlfenster). */
void AvibeLookupComplete(struct AvibeLookup *lk, struct AvibeWorkspace *ws,
                         struct AvibeProject *project);

/* ReturnIDs der Fenster; TRUE, wenn sie dazugehoerten. */
BOOL AvibeLookupHandle(struct AvibeLookup *lk, struct AvibeWorkspace *ws,
                       LONG returnID);

#endif
