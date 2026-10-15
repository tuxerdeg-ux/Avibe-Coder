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
void AvibeUiUpdateStatusLine(Object *status, Object *editor, BOOL changed,
                             CONST_STRPTR lineEnding);

#endif /* AVIBE_UI_STATE_H */