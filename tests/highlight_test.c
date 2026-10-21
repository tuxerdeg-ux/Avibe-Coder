/* Test des Syntax-Tokenizers auf dem Entwicklungsrechner:
 *   gcc -Wall -Wextra -Itests/stub -Ilibrary/include -o /tmp/hl tests/highlight_test.c library/src/avibe_highlight.c && /tmp/hl datei.c [-t]
 * -t: Tokenliste (start:laenge:art), sonst ANSI-Farben. Sprache nach Dateiname. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <exec/types.h>
#include "avibe_highlight.h"

static const char *col[AVIBE_TOK_COUNT] = {
    "", "\033[1;34m", "\033[36m", "\033[35m", "\033[32m", "\033[90m",
    "\033[33m", "\033[1;33m", "\033[31m", "\033[1;35m", "\033[1;36m" };

int main(int argc, char **argv)
{
    FILE *f; char line[4096]; ULONG lang, state = 0, n, i, pos;
    struct AvibeToken tok[256]; int raw = argc > 2 && !strcmp(argv[2], "-t");
    if (argc < 2) return 1;
    lang = AvibeHighlightLanguageFromName(argv[1]);
    fprintf(stderr, "Sprache: %s\n", AvibeHighlightLanguageName(lang));
    f = fopen(argv[1], "rb"); if (!f) return 1;
    while (fgets(line, sizeof line, f))
    {
        ULONG len = strlen(line);
        state = AvibeHighlightLine(lang, line, len, state, tok, 256, &n);
        if (raw) { for (i = 0; i < n; i++) printf("%u:%u:%u ", tok[i].start, tok[i].length, tok[i].type); printf("\n"); continue; }
        pos = 0;
        for (i = 0; i < n; i++)
        {
            fwrite(line + pos, 1, tok[i].start - pos, stdout);
            printf("%s", col[tok[i].type]); fwrite(line + tok[i].start, 1, tok[i].length, stdout); printf("\033[0m");
            pos = tok[i].start + tok[i].length;
        }
        fwrite(line + pos, 1, len - pos, stdout);
    }
    return 0;
}
