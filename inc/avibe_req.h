#ifndef AVIBE_REQ_H
#define AVIBE_REQ_H

#include <exec/types.h>
#include <libraries/mui.h>

/* Zeigt den ASL-Dateiauswahldialog und liefert einen mit FreeVec freizugebenden
 * vollstaendigen Dateipfad zurueck. */
BOOL AvibeRequestFile(Object *app, Object *parentWindow, BOOL save,
                      CONST_STRPTR initialPath, STRPTR *selectedPath);

#endif /* AVIBE_REQ_H */
