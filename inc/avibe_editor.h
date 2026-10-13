#ifndef AVIBE_EDITOR_H
#define AVIBE_EDITOR_H

#include <exec/types.h>
#include <libraries/mui.h>

/* Editor-Objekt erzeugen. */
BOOL AvibeEditorInit(void);
BOOL AvibeEditorShutdown(void);
Object *AvibeEditorCreate(Object **editorOut, Object **lineNumbersOut);
BOOL AvibeEditorUpdateLineNumbers(Object *editor, Object *lineNumbers);
BOOL AvibeEditorScrollLineNumbers(Object *editor, Object *lineNumbers);
BOOL AvibeEditorSyncLineNumbers(Object *editor, Object *lineNumbers);
BOOL AvibeEditorRefreshLineCount(Object *editor);

/* Exportpuffer des Dokumenttexts mit FreeVec freigeben. */
STRPTR AvibeEditorExportText(Object *editor);
BOOL AvibeEditorSetText(Object *editor, CONST_STRPTR text);
void AvibeEditorMarkSaved(Object *editor);

/* Editorinformationen abfragen. */
ULONG AvibeEditorGetCursorPos(Object *editor);
ULONG AvibeEditorGetLineCount(Object *editor);
BOOL AvibeEditorIsChanged(Object *editor);

#endif
