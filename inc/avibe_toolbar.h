/*
 * avibe_toolbar.h - Werkzeugleiste (TheBar.mcc / TheBarVirt.mcc)
 *
 * Die Schaltflaechen loesen dieselben Auftraege aus wie die Menuepunkte
 * (MUIM_Application_ReturnID mit AVIBE_MENU_...), die Hauptschleife in main.c
 * behandelt sie also gleich.
 *
 * Avibe Coder - GNU LGPL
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

/* Loescht die beim Start nach T: geschriebene Bilddatei (beim Beenden aufrufen). */
void AvibeToolbarCleanup(void);

#endif /* AVIBE_TOOLBAR_H */
