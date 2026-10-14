#ifndef AVIBE_EDITOR_H
#define AVIBE_EDITOR_H

#include <exec/types.h>
#include <libraries/mui.h>

/* Editor-Objekt erzeugen. */
BOOL AvibeEditorInit(void);
BOOL AvibeEditorShutdown(void);
Object *AvibeEditorCreate(Object **editorOut, Object **lineNumbersOut);
BOOL AvibeEditorUpdateLineNumbers(Object *editor, Object *lineNumbers);
/* Rendert mit der zuletzt bekannten Zeilenzahl, ohne einen Text-Export. */
BOOL AvibeEditorScrollLineNumbers(Object *editor, Object *lineNumbers);
BOOL AvibeEditorSyncLineNumbers(Object *editor, Object *lineNumbers);
/* Markiert die zwischengespeicherte Gesamtzeilenzahl als veraltet. */
void AvibeEditorMarkLineCountDirty(void);
/* Aktualisiert die Gesamtzeilenzahl nur, wenn sie als veraltet markiert ist. */
BOOL AvibeEditorRefreshLineCount(Object *editor);

/* Exportpuffer des Dokumenttexts mit FreeVec freigeben. */
STRPTR AvibeEditorExportText(Object *editor);
BOOL AvibeEditorSetText(Object *editor, CONST_STRPTR text);
void AvibeEditorMarkSaved(Object *editor);

/* Abfragen, ob der Editor Aenderungen meldet. */
BOOL AvibeEditorIsChanged(Object *editor);

#endif
