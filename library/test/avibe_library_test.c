/*
 * avibe.library - Laufzeittest auf dem Amiga (Version, Highlighting, Symbole)
 * Copyright 2026 Christian Foltin
 *
 * Bauen: make -C library test   (Ergebnis: library/bin/avibe_library_test)
 * Die Bibliothek vorher nach LIBS: kopieren und "Avail FLUSH" ausfuehren.
 */

#include <exec/types.h>
#include <exec/interfaces.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <interfaces/avibe.h>
#include <avibe_lib_version.h>
#include <avibe_highlight.h>
#include <avibe_symbols.h>

static const char *tokenNames[AVIBE_TOK_COUNT] =
{
    "normal", "Schluesselwort", "Typ", "Zahl", "String", "Kommentar",
    "Praeprozessor", "Funktion", "Variable", "Marke", "Konstante"
};

static ULONG ShowLine(struct AvibeIFace *iface, ULONG lang, ULONG state,
                      CONST_STRPTR text)
{
    struct AvibeToken tokens[32];
    ULONG count = 0;
    ULONG length = 0;
    ULONG i;

    while (text[length] != '\0')
        length++;

    state = iface->HighlightLine(lang, text, length, state, tokens, 32, &count);

    IDOS->Printf("  %s\n", text);
    for (i = 0; i < count; i++)
    {
        IDOS->Printf("    %3lu +%-3lu %s\n", tokens[i].start, tokens[i].length,
                     tokenNames[tokens[i].type < AVIBE_TOK_COUNT ? tokens[i].type : 0]);
    }
    IDOS->Printf("    Zustand fuer die naechste Zeile: %lu\n", state);
    return state;
}

int main(void)
{
    struct Library *lib;
    struct AvibeIFace *iface;
    struct AvibeVersionInfo info;
    ULONG lang;
    ULONG state;

    IDOS->Printf("avibe.library Test (Version, Highlighting, Symbole)\n");

    lib = IExec->OpenLibrary("avibe.library", 1);
    if (lib == NULL)
    {
        IDOS->Printf("FEHLER: avibe.library konnte nicht geoeffnet werden.\n");
        return 10;
    }

    iface = (struct AvibeIFace *)IExec->GetInterface(lib, "main", 1, NULL);
    if (iface == NULL)
    {
        IDOS->Printf("FEHLER: Interface main konnte nicht bezogen werden.\n");
        IExec->CloseLibrary(lib);
        return 11;
    }

    if (iface->GetVersionInfo(&info, sizeof(info)))
    {
        IDOS->Printf("Bibliothek %lu.%lu, API %lu.%lu, ABI %lu\n",
                     info.avi_LibraryVersion, info.avi_LibraryRevision,
                     info.avi_APIMajor, info.avi_APIMinor,
                     info.avi_ABIVersion);
        if (info.avi_APIMajor == 1 && info.avi_APIMinor < 1)
            IDOS->Printf("FEHLER: alte Bibliothek ohne Highlighting.\n");
    }
    else
        IDOS->Printf("FEHLER: GetVersionInfo schlug fehl.\n");

    lang = iface->HighlightLanguageFromName("test/main.c");
    IDOS->Printf("Sprache zu \"test/main.c\": %s\n",
                 iface->HighlightLanguageName(lang));
    IDOS->Printf("Sprache zu \"Makefile\": %s\n",
                 iface->HighlightLanguageName(
                     iface->HighlightLanguageFromName("Makefile")));

    state = AVIBE_HL_STATE_START;
    state = ShowLine(iface, lang, state, "#include <exec/types.h>");
    state = ShowLine(iface, lang, state, "static int x = 0x1F; /* Kommentar");
    state = ShowLine(iface, lang, state, "noch Kommentar */ char *s = \"Text\";");

    if (info.avi_APIMajor == 1 && info.avi_APIMinor >= 2)
    {
        static const char source[] =
            "#define MAX 5\n"
            "struct Node { int x; };\n"
            "static int add(int a, int b)\n"
            "{\n"
            "    printf(\"Summe\");\n"
            "    return a + b;\n"
            "}\n";
        struct AvibeSymbol symbols[16];
        static const char *kinds[] = { "?", "Funktion", "String", "Symbol" };
        ULONG found = 0, total, i;

        total = iface->ScanSymbols(AVIBE_LANG_C, source, sizeof(source) - 1,
                                   symbols, 16, &found);
        IDOS->Printf("Symbolsuche: %lu Fundstellen (erwartet 4)\n", total);
        for (i = 0; i < found; i++)
            IDOS->Printf("  Zeile %-3lu %-9s %s\n", symbols[i].line,
                         kinds[symbols[i].kind <= AVIBE_SYM_SYMBOL ? symbols[i].kind : 0],
                         symbols[i].name);
    }
    else
        IDOS->Printf("Symbolsuche: nicht vorhanden (Bibliothek aelter als API 1.2)\n");

    IExec->DropInterface((struct Interface *)iface);
    IExec->CloseLibrary(lib);
    IDOS->Printf("Test beendet.\n");
    return 0;
}
