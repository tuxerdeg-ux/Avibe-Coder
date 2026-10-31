#ifndef AVIBE_UI_STATE_H
#define AVIBE_UI_STATE_H

#include <exec/types.h>
#include <libraries/mui.h>

void AvibeUiShowMessage(Object *app, Object *window, CONST_STRPTR title,
                        CONST_STRPTR message);
void AvibeUiShowFileError(Object *app, Object *window, CONST_STRPTR action,
                          CONST_STRPTR path, LONG dosError);
void AvibeUiUpdateWindowTitle(Object *window, CONST_STRPTR documentPath,
                              BOOL changed);
/* Statuslampe vor der Statuszeile: Lamp.mcc (gruen = bereit), wenn die Klasse
   installiert ist; sonst ein leerer Platzhalter, und die Statuszeile beginnt
   wieder mit dem Text "Bereit". Vor AvibeUiInitialStatusText() und
   AvibeUiUpdateStatusLine() aufrufen. */
Object *AvibeUiCreateStatusLamp(void);

/* Lampe auf Rot (beschaeftigt: Bauen, Programm oder Shell-Befehl laeuft) oder
   Gruen (bereit) schalten; zeichnet nur bei einer Aenderung. Ohne Lamp.mcc
   passiert nichts. */
void AvibeUiSetStatusBusy(BOOL busy);

/* Text der Statuszeile direkt nach dem Start. */
CONST_STRPTR AvibeUiInitialStatusText(void);

void AvibeUiUpdateStatusLine(Object *status, Object *editor, BOOL changed,
                             CONST_STRPTR lineEnding);

#endif /* AVIBE_UI_STATE_H */