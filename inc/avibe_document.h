#ifndef AVIBE_DOCUMENT_H
#define AVIBE_DOCUMENT_H

#include <exec/types.h>
#include <libraries/mui.h>

struct AvibeDocumentContext
{
    Object *app;
    Object *parentWindow;
    Object *editor;
    Object *lineNumbers;
};

/* Zeilenende des aktuellen Dokuments: wird beim Oeffnen erkannt, beim Speichern
   wieder geschrieben und in der Statuszeile angezeigt. */
CONST_STRPTR AvibeDocumentLineEndingName(void);

BOOL AvibeDocumentSave(const struct AvibeDocumentContext *context,
                       STRPTR *documentPath, BOOL forceDialog);
BOOL AvibeDocumentConfirmReplace(const struct AvibeDocumentContext *context,
                                 STRPTR *documentPath);
BOOL AvibeDocumentConfirmQuit(const struct AvibeDocumentContext *context,
                              STRPTR *documentPath);
void AvibeDocumentOpen(const struct AvibeDocumentContext *context,
                       STRPTR *documentPath);
void AvibeDocumentNew(const struct AvibeDocumentContext *context,
                      STRPTR *documentPath);

#endif /* AVIBE_DOCUMENT_H */