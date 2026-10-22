#ifndef AVIBE_INTERFACE_DEF_H
#define AVIBE_INTERFACE_DEF_H

/*
** Interface "main" von avibe.library (nach dem Muster von idltool 52.1;
** Quelle der Wahrheit ist library/idl/avibe.xml).
*/

#ifndef EXEC_TYPES_H
#include <exec/types.h>
#endif
#ifndef EXEC_EXEC_H
#include <exec/exec.h>
#endif
#ifndef EXEC_INTERFACES_H
#include <exec/interfaces.h>
#endif

#ifndef AVIBE_LIB_VERSION_H
#include <avibe_lib_version.h>
#endif
#ifndef AVIBE_HIGHLIGHT_H
#include <avibe_highlight.h>
#endif
#ifndef AVIBE_SYMBOLS_H
#include <avibe_symbols.h>
#endif

struct AvibeIFace
{
	struct InterfaceData Data;

	ULONG APICALL (*Obtain)(struct AvibeIFace *Self);
	ULONG APICALL (*Release)(struct AvibeIFace *Self);
	void APICALL (*Expunge)(struct AvibeIFace *Self);
	struct Interface * APICALL (*Clone)(struct AvibeIFace *Self);
	ULONG APICALL (*GetVersion)(struct AvibeIFace *Self);
	CONST_STRPTR APICALL (*GetVersionString)(struct AvibeIFace *Self);
	BOOL APICALL (*GetVersionInfo)(struct AvibeIFace *Self, struct AvibeVersionInfo * info, ULONG structSize);
	ULONG APICALL (*HighlightLine)(struct AvibeIFace *Self, ULONG lang, CONST_STRPTR text, ULONG length, ULONG state, struct AvibeToken * tokens, ULONG maxTokens, ULONG * count);
	ULONG APICALL (*HighlightLanguageFromName)(struct AvibeIFace *Self, CONST_STRPTR name);
	CONST_STRPTR APICALL (*HighlightLanguageName)(struct AvibeIFace *Self, ULONG lang);
	ULONG APICALL (*ScanSymbols)(struct AvibeIFace *Self, ULONG lang, CONST_STRPTR text, ULONG length, struct AvibeSymbol * out, ULONG max, ULONG * count);
};

#endif /* AVIBE_INTERFACE_DEF_H */
