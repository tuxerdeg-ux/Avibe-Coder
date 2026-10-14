/* Gemeinsames Debug-Protokoll fuer alle Module (nur im DEV-Build aktiv).
 *
 * Die eigentliche DOS-Ausgabe liegt einmalig in src/main.c, damit das
 * Root-Makefile um keine zusaetzliche Quelldatei erweitert werden muss. Die
 * Funktionen sind dort deshalb global deklariert. Im PROD-Build (ohne
 * AVIBE_DEV) werden saemtliche Aufrufe hier zu No-Ops uebersetzt.
 */
#ifndef AVIBE_LOG_H
#define AVIBE_LOG_H

#include <exec/types.h>

#ifdef AVIBE_DEV

/* Oeffnet die Logdatei (Pfad via -DAVIBE_LOG_PATH). Rueckgabe 1 = Erfolg. */
int  AvibeLogOpen(void);

/* Schreibt `length` Bytes roh in die Logdatei. */
void AvibeLog(const char *message, ULONG length);

/* Schreibt "Ereignis (Wert)\n" in die Logdatei. */
void AvibeLogEvent(const char *event, ULONG value);

void AvibeLogClose(void);

/* Bequeme Variante fuer Stringliterale inkl. abschliessendem Nullbyte. */
#define AVIBE_LOG(message) AvibeLog((message), sizeof(message) - 1)

#else

#define AVIBE_LOG(message) ((void)0)
#define AvibeLogEvent(event, value) ((void)0)

#endif /* AVIBE_DEV */

#endif /* AVIBE_LOG_H */
