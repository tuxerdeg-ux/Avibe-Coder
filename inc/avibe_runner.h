#ifndef AVIBE_RUNNER_H
#define AVIBE_RUNNER_H

/*
 * Fuehrt einen AmigaDOS-Befehl asynchron aus und liefert seine Ausgabe
 * stueckweise (fuer den Build). Gleiche Technik wie die eingebaute Shell:
 * Ein Hilfsprozess startet den Befehl mit SystemTags (Ausgabe in eine PIPE:)
 * und liest die Pipe; das Hauptprogramm holt die Daten mit AvibeRunnerRead(),
 * wenn sein Signal kommt.
 */

#include <exec/types.h>
#include <exec/tasks.h>

struct AvibeRunner;

/*
 * Befehl starten. dir = Arbeitsordner (leer = unveraendert), owner/sigMask =
 * wer bei neuer Ausgabe geweckt wird, tag = kurze Kennung fuer Namen (z. B.
 * "build"), paths = zusaetzliche Suchpfade, durch Komma getrennt (leer = keine).
 * NULL, wenn nichts gestartet werden konnte.
 */
struct AvibeRunner *AvibeRunnerStart(CONST_STRPTR command, CONST_STRPTR dir,
                                     struct Task *owner, ULONG sigMask,
                                     CONST_STRPTR tag, CONST_STRPTR paths);

/*
 * Bis zu max Bytes Ausgabe holen (nicht nullterminiert). Rueckgabe: Anzahl.
 * finished wird TRUE, wenn der Befehl zu Ende ist und alles geholt wurde;
 * failed: konnte nicht gestartet werden; aborted: per Abort beendet.
 */
ULONG AvibeRunnerRead(struct AvibeRunner *runner, UBYTE *dest, ULONG max,
                      BOOL *finished, BOOL *failed, BOOL *aborted);

/* Ctrl-C an den Befehl schicken. */
void AvibeRunnerAbort(struct AvibeRunner *runner);

/* Lauf freigeben (nach finished). Laeuft er noch, wird er abgekoppelt. */
void AvibeRunnerFree(struct AvibeRunner *runner);

#endif /* AVIBE_RUNNER_H */
