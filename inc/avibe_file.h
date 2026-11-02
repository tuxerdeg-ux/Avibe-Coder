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

/* Lokale oder globale Variable (ENV:) lesen; FALSE, wenn sie fehlt. */
BOOL AvibeFileGetVar(CONST_STRPTR name, STRPTR out, ULONG size);

/* TRUE, wenn die Datei oder der Ordner existiert. */
BOOL AvibeFileExists(CONST_STRPTR path);

/*
 * Sicherungskopie anlegen: benennt die vorhandene Datei in "<pfad>.bak" um
 * (eine alte .bak-Datei wird ersetzt). TRUE auch dann, wenn es nichts zu
 * sichern gab. AvibeFileRestoreBackup() macht das rueckgaengig, wenn das
 * anschliessende Schreiben scheitert.
 */
BOOL AvibeFileBackup(CONST_STRPTR path);
void AvibeFileRestoreBackup(CONST_STRPTR path);

/* Ordner anlegen (kein Fehler, wenn es ihn schon gibt) bzw. Datei loeschen. */
BOOL AvibeFileMakeDir(CONST_STRPTR path);
BOOL AvibeFileDelete(CONST_STRPTR path);

/* Benennt eine Datei oder einen Ordner um (auch in einen anderen Ordner). */
BOOL AvibeFileRename(CONST_STRPTR oldPath, CONST_STRPTR newPath);

void AvibeFileFree(APTR buffer);

#endif /* AVIBE_FILE_H */
