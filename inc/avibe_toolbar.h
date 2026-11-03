/*
 * avibe_toolbar.h - Werkzeugleiste (TheBar.mcc / TheBarVirt.mcc)
 *
 * Die Schaltflaechen loesen dieselben Auftraege aus wie die Menuepunkte
 * (MUIM_Application_ReturnID mit AVIBE_MENU_...), die Hauptschleife in main.c
 * behandelt sie also gleich.
 *
 * Avibe Coder - Copyright (C) 2026 Christian Foltin, alle Rechte vorbehalten
 */
#ifndef AVIBE_TOOLBAR_H
#define AVIBE_TOOLBAR_H

#include <exec/types.h>
#include <intuition/classusr.h>

/* Erzeugt die Leiste (in einer Scrollgroup, damit sie bei schmalem Fenster
   scrollbar bleibt). barOut: das TheBar-Objekt fuer AvibeToolbarConnect().
   NULL, wenn TheBar.mcc/TheBarVirt.mcc fehlen. */
Object *AvibeToolbarCreate(Object **barOut);

/* Nach dem Anlegen der Anwendung: Schaltflaechen mit der Anwendung verbinden. */
void AvibeToolbarConnect(Object *bar, Object *app);

/* Zustandsbits fuer AvibeToolbarUpdate: gesetzt = Aktion moeglich. */
#define AVIBE_TB_SAVE       0x0001   /* aktives Dokument geaendert oder ohne Datei */
#define AVIBE_TB_SAVE_ALL   0x0002   /* irgendein Dokument geaendert */
#define AVIBE_TB_UNDO       0x0004
#define AVIBE_TB_REDO       0x0008
#define AVIBE_TB_SELECTION  0x0010   /* Text markiert (Ausschneiden, Kopieren) */
#define AVIBE_TB_PROJECT    0x0020   /* ein Projekt ist offen */
#define AVIBE_TB_RUNNING    0x0040   /* Bauen oder Programm laeuft */

/* Symbole ausgrauen, die jetzt nichts bewirken. Billig, wenn sich der Zustand
   nicht aenderte; jeden Schleifendurchlauf aufrufbar. */
void AvibeToolbarUpdate(Object *bar, ULONG state);

/* Loescht die beim Start nach T: geschriebene Bilddatei (beim Beenden aufrufen). */
void AvibeToolbarCleanup(void);

#endif /* AVIBE_TOOLBAR_H */
