#ifndef AVIBE_DOCUMENT_H
#define AVIBE_DOCUMENT_H

#include <exec/types.h>
#include <libraries/mui.h>
#include <utility/hooks.h>

/* Ein offenes Dokument: eigener Editor, eigener Reiter, eigener Pfad. */
struct AvibeDocument
{
    Object *editor;      /* AvibeEditor-Objekt */
    Object *layout;      /* Seite im Seitenwechsler: Editor und Scrollleiste */
    Object *tabGroup;    /* Reiter: Beschriftung und Schliessknopf */
    Object *tabButton;
    Object *tabClose;
    STRPTR path;         /* NULL fuer ein neues, unbenanntes Dokument */
    ULONG eol;           /* Zeilenende der Datei (LF, CRLF, CR) */
    BOOL eolMixed;
    LONG slot;           /* feste Nummer 0..31 fuer die Reiter-ReturnIDs */
    ULONG untitledNo;    /* laufende Nummer fuer "Unbenannt N" */
    char label[96];      /* Reiterbeschriftung (Dateiname, bei Aenderung mit *) */
    ULONG language;      /* AVIBE_LANG_xxx der Syntaxfaerbung (wirksame Sprache) */
    ULONG languageChoice; /* Menuewahl: 0 = automatisch (Dateiendung), sonst Sprache + 1 */
    struct Hook syntaxHook; /* Hook fuer MUIA_AvibeEditor_SyntaxHook (h_Data: Sprache) */
    BOOL syntaxDirty;    /* Text wurde geaendert, Farben noch nicht nachgefuehrt */
    ULONG textRevision;  /* aendert sich bei jeder Textaenderung (nur fuer Dokumente mit Syntaxsprache), global eindeutig */
};

struct AvibeDocumentContext
{
    Object *app;
    Object *parentWindow;
};

/* Naechste globale Revisionsnummer (nie 0, nie zweimal vergeben). */
ULONG AvibeDocumentNextRevision(void);

/* Zeilenende des Dokuments: wird beim Oeffnen erkannt, beim Speichern
   wieder geschrieben und in der Statuszeile angezeigt. */
CONST_STRPTR AvibeDocumentLineEndingName(const struct AvibeDocument *doc);

/* Zeilenende aus dem geladenen Text bestimmen (haeufigste Art gewinnt). */
void AvibeDocumentDetectEol(struct AvibeDocument *doc, CONST_STRPTR text,
                            ULONG length);

/* Pfad des Dokuments setzen (der Pfad wird kopiert, NULL loescht ihn). */
BOOL AvibeDocumentSetPath(struct AvibeDocument *doc, CONST_STRPTR path);

BOOL AvibeDocumentSave(const struct AvibeDocumentContext *context,
                       struct AvibeDocument *doc, BOOL forceDialog);

/* Fragt bei ungespeicherten Aenderungen nach. TRUE: das Dokument darf
   geschlossen werden. */
BOOL AvibeDocumentConfirmClose(const struct AvibeDocumentContext *context,
                               struct AvibeDocument *doc);

#endif /* AVIBE_DOCUMENT_H */
