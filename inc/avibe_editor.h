#ifndef AVIBE_EDITOR_H
#define AVIBE_EDITOR_H

#include <exec/types.h>
#include <libraries/mui.h>

/* Klassenname und Attribute von AvibeEditor.mcc (Quellen in editor_mcc/). */
#include "../editor_mcc/include/mui/AvibeEditor_mcc.h"

/* Editor-Objekt erzeugen. */
BOOL AvibeEditorInit(void);
BOOL AvibeEditorShutdown(void);
Object *AvibeEditorCreate(Object **editorOut);

/* Zeilennummernrand von AvibeEditor.mcc ein- oder ausschalten und abfragen. */
void AvibeEditorSetLineNumbers(Object *editor, BOOL show);
BOOL AvibeEditorGetLineNumbers(Object *editor);
void AvibeEditorSetShowWhitespace(Object *editor, BOOL show);
void AvibeEditorSetFolding(Object *editor, BOOL enable);
void AvibeEditorFoldAll(Object *editor);
void AvibeEditorUnfoldAll(Object *editor);

/* Exportpuffer des Dokumenttexts mit FreeVec freigeben. */
STRPTR AvibeEditorExportText(Object *editor);
BOOL AvibeEditorSetText(Object *editor, CONST_STRPTR text);
void AvibeEditorMarkSaved(Object *editor);

/* Abfragen, ob der Editor Aenderungen meldet. */
BOOL AvibeEditorIsChanged(Object *editor);

#endif
