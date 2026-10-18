/* Dateioperationen mit AmigaDOS */
#ifndef AVIBE_FILE_H
#define AVIBE_FILE_H

#include <exec/types.h>

/* Liest eine Textdatei in einen mit AvibeFileFree freizugebenden Puffer. */
BOOL AvibeFileRead(CONST_STRPTR path, STRPTR *contents, ULONG *length,
                   LONG *dosError);

/* Schreibt einen nullterminierten Text vollstaendig in eine Datei. */
BOOL AvibeFileWrite(CONST_STRPTR path, CONST_STRPTR contents,
                    LONG *dosError);

/* TRUE, wenn beide Pfade dieselbe Datei bezeichnen. */
BOOL AvibeFileIsSame(CONST_STRPTR first, CONST_STRPTR second);

void AvibeFileFree(APTR buffer);

#endif /* AVIBE_FILE_H */
