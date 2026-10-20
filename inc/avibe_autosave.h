#ifndef AVIBE_AUTOSAVE_H
#define AVIBE_AUTOSAVE_H

/*
 * Automatisches Sichern und Wiederherstellen nach einem Absturz.
 *
 * Alle N Minuten (Einstellung "Allgemein") wird der Text jedes geaenderten
 * Dokuments in ENVARC:AvibeCoder.recover/ abgelegt (docN.txt, N = Slot des
 * Dokuments) und in index.txt vermerkt (eine Zeile je Dokument:
 * "Slot<TAB>Pfad", der Pfad ist bei unbenannten Dokumenten leer). Die
 * eigentlichen Dateien werden dabei nie veraendert. Beim normalen Beenden
 * werden die Sicherungen geloescht; findet Avibe Coder beim Start welche,
 * fragt es, ob sie wiederhergestellt werden sollen.
 *
 * Der Takt kommt von timer.device; das Signal wird in der Hauptschleife
 * zusammen mit den uebrigen Signalen abgewartet.
 */

#include <exec/types.h>

struct AvibeWorkspace;
struct MsgPort;
struct TimeRequest;

#define AVIBE_RECOVER_DIR   "ENVARC:AvibeCoder.recover"
#define AVIBE_RECOVER_INDEX "ENVARC:AvibeCoder.recover/index.txt"

struct AvibeAutosave
{
    struct MsgPort *port;
    struct TimeRequest *request;
    BOOL deviceOpen;
    BOOL pending;        /* eine Zeitanforderung laeuft */
    ULONG minutes;       /* 0 = aus */
};

/* Timer vorbereiten; FALSE, wenn timer.device nicht verfuegbar ist (das
   Programm laeuft dann ohne automatisches Sichern weiter). */
BOOL AvibeAutosaveInit(struct AvibeAutosave *as);

/* Takt in Minuten einstellen (0 = aus); wirkt sofort. */
void AvibeAutosaveSetInterval(struct AvibeAutosave *as, ULONG minutes);

/* Signalmaske fuer Wait(); 0, wenn der Timer nicht laeuft. */
ULONG AvibeAutosaveSignalMask(const struct AvibeAutosave *as);

/* Sichert die geaenderten Dokumente, wenn der Takt abgelaufen ist. */
void AvibeAutosavePoll(struct AvibeAutosave *as, struct AvibeWorkspace *ws);

/* Sicherungen loeschen (normales Beenden oder bewusstes Verwerfen). */
void AvibeAutosaveClear(void);

/*
 * Beim Start: gibt es Sicherungen eines abgestuerzten Laufs, wird gefragt und
 * bei Zustimmung jedes Dokument als geaendertes Dokument geoeffnet. TRUE,
 * wenn Dokumente wiederhergestellt wurden.
 */
BOOL AvibeAutosaveRecover(struct AvibeWorkspace *ws);

void AvibeAutosaveFree(struct AvibeAutosave *as);

#endif /* AVIBE_AUTOSAVE_H */
