#ifndef AVIBE_SYNTAX_H
#define AVIBE_SYNTAX_H

/*
 * Syntaxfaerbung: Anbindung von avibe.library (Tokenizer) an den Editor.
 *
 * Die Bibliothek wird beim Start geoeffnet. Fehlt sie oder ist sie zu alt
 * (API 1.1 noetig), bleibt der Text ungefaerbt; sonst setzt die App pro
 * Dokument einen Hook und die Farbtabelle am Editor (AvibeEditor.mcc) und
 * loest MUIM_AvibeEditor_Colorize aus: nach dem Oeffnen, nach "Speichern
 * unter", nach geaenderten Einstellungen und kurz nach dem Tippen.
 */

#include <exec/types.h>

struct AvibeDocument;
struct AvibeWorkspace;
struct AvibeSymbol;

/* avibe.library oeffnen; FALSE, wenn es nicht benutzbar ist (nicht schlimm). */
BOOL AvibeSyntaxInit(void);
void AvibeSyntaxFree(void);
BOOL AvibeSyntaxAvailable(void);

/* Sprache aus dem Dateinamen bestimmen, Hook und Farben setzen, faerben.
   Ohne Bibliothek, ohne Sprache oder bei abgeschalteter Faerbung werden
   vorhandene Farben entfernt. */
void AvibeSyntaxSetupDocument(struct AvibeDocument *doc);

/* Alle Dokumente neu einrichten (nach geaenderten Einstellungen). */
void AvibeSyntaxApplyAll(struct AvibeWorkspace *ws);

/* In der Hauptschleife aufrufen: erkennt Textaenderungen und faerbt kurz
   nach der letzten Aenderung neu. */
void AvibeSyntaxPoll(struct AvibeWorkspace *ws);

/* Signalmaske der Wartezeit (fuer Wait()). */
ULONG AvibeSyntaxSignalMask(void);

/* Symbolsuche der Bibliothek (API 1.2). Ohne Bibliothek oder mit zu alter
   Bibliothek ist Available FALSE und Scan liefert 0. Beschreibung der
   Parameter: library/include/avibe_symbols.h (AvibeScanSymbols). */
BOOL AvibeSyntaxSymbolsAvailable(void);
ULONG AvibeSyntaxScanSymbols(ULONG lang, CONST_STRPTR text, ULONG length,
                             struct AvibeSymbol *out, ULONG max, ULONG *count);

/* Anzeigename der Sprache des Dokuments ("C/C++", "Text", ...). */
CONST_STRPTR AvibeSyntaxLanguageName(const struct AvibeDocument *doc);

#endif /* AVIBE_SYNTAX_H */
