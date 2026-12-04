/* Test der Sprachen AmigaGuide, HTML und der AmigaOS-Faerbung in C:
 *   gcc -Wall -Wextra -Itests/stub -Ilibrary/include -o /tmp/langs tests/langs_test.c library/src/avibe_highlight.c && /tmp/langs */
#include <stdio.h>
#include <string.h>
#include <exec/types.h>
#include "avibe_highlight.h"

static int fails;

/* Prueft, dass im Text an Offset 'at' ein Token der Art 'type' beginnt. */
static void Has(ULONG lang, ULONG state, const char *text, ULONG at, ULONG type,
                const char *what, ULONG *endState)
{
    struct AvibeToken t[64];
    ULONG n = 0, k, st;
    BOOL found = FALSE;

    st = AvibeHighlightLine(lang, text, (ULONG)strlen(text), state, t, 64, &n);
    for (k = 0; k < n; k++)
        if (t[k].start == at && t[k].type == type)
            found = TRUE;
    if (!found)
    {
        printf("FEHLER: %s (\"%s\" bei %lu, Art %lu)\n", what, text,
               (unsigned long)at, (unsigned long)type);
        fails++;
    }
    if (endState != NULL)
        *endState = st;
}

int main(void)
{
    ULONG st;

    Has(AVIBE_LANG_GUIDE, 0, "@node main \"Titel\"", 0, AVIBE_TOK_PREPROC, "guide: @node", NULL);
    Has(AVIBE_LANG_GUIDE, 0, "@node main \"Titel\"", 6, AVIBE_TOK_LABEL, "guide: Knotenname", NULL);
    Has(AVIBE_LANG_GUIDE, 0, "@node main \"Titel\"", 11, AVIBE_TOK_STRING, "guide: Titel", NULL);
    Has(AVIBE_LANG_GUIDE, 0, "@rem Notiz", 0, AVIBE_TOK_COMMENT, "guide: @rem", NULL);
    Has(AVIBE_LANG_GUIDE, 0, "  @{b}fett@{ub} @{\"x\" link start}", 2, AVIBE_TOK_KEYWORD, "guide: @{b}", NULL);
    Has(AVIBE_LANG_GUIDE, 0, "@{\"x\" link start}", 11, AVIBE_TOK_LABEL, "guide: link-Ziel", NULL);

    Has(AVIBE_LANG_HTML, 0, "<p class=\"a\">x &amp; y</p>", 0, AVIBE_TOK_KEYWORD, "html: Tag", NULL);
    Has(AVIBE_LANG_HTML, 0, "<p class=\"a\">x &amp; y</p>", 3, AVIBE_TOK_VARIABLE, "html: Attribut", NULL);
    Has(AVIBE_LANG_HTML, 0, "<p class=\"a\">x &amp; y</p>", 9, AVIBE_TOK_STRING, "html: Wert", NULL);
    Has(AVIBE_LANG_HTML, 0, "<p class=\"a\">x &amp; y</p>", 15, AVIBE_TOK_CONSTANT, "html: Entity", NULL);
    Has(AVIBE_LANG_HTML, 0, "<!-- a", 0, AVIBE_TOK_COMMENT, "html: Kommentar offen", &st);
    Has(AVIBE_LANG_HTML, st, "b --> <br>", 0, AVIBE_TOK_COMMENT, "html: Kommentar Fortsetzung", &st);
    if (st != 0) { printf("FEHLER: html: Zustand nach --> nicht 0\n"); fails++; }
    Has(AVIBE_LANG_HTML, 0, "<a href=x", 3, AVIBE_TOK_VARIABLE, "html: Tag ueber Zeilenende", &st);
    Has(AVIBE_LANG_HTML, st, "  id=y>text", 6, AVIBE_TOK_KEYWORD, "html: Tag-Ende in Folgezeile", &st);
    if (st != 0) { printf("FEHLER: html: Tag-Zustand nicht beendet\n"); fails++; }

    Has(AVIBE_LANG_HOLLYWOOD, 0, "@VERSION 11, 0", 0, AVIBE_TOK_PREPROC, "hw: @VERSION", NULL);
    Has(AVIBE_LANG_HOLLYWOOD, 0, "@VERSION 11, 0", 9, AVIBE_TOK_NUMBER, "hw: Zahl", NULL);
    Has(AVIBE_LANG_HOLLYWOOD, 0, "iF a = 1", 0, AVIBE_TOK_KEYWORD, "hw: If ohne Gross-/Kleinschreibung", NULL);
    Has(AVIBE_LANG_HOLLYWOOD, 0, "OpenDisplay(1)", 0, AVIBE_TOK_FUNCTION, "hw: Befehl", NULL);
    Has(AVIBE_LANG_HOLLYWOOD, 0, "WaitLeftMouse", 0, AVIBE_TOK_FUNCTION, "hw: Befehl ohne Klammern", NULL);
    Has(AVIBE_LANG_HOLLYWOOD, 0, "Function p_Go()", 9, AVIBE_TOK_FUNCTION, "hw: Funktionsname", NULL);
    Has(AVIBE_LANG_HOLLYWOOD, 0, "a = $FF", 4, AVIBE_TOK_NUMBER, "hw: Hex $FF", NULL);
    Has(AVIBE_LANG_HOLLYWOOD, 0, "x = #CENTER", 4, AVIBE_TOK_CONSTANT, "hw: #-Konstante", NULL);
    Has(AVIBE_LANG_HOLLYWOOD, 0, "x = True", 4, AVIBE_TOK_CONSTANT, "hw: True", NULL);
    Has(AVIBE_LANG_HOLLYWOOD, 0, "Print(\"a;b\") ; Notiz", 6, AVIBE_TOK_STRING, "hw: String mit ;", NULL);
    Has(AVIBE_LANG_HOLLYWOOD, 0, "Print(\"a;b\") ; Notiz", 13, AVIBE_TOK_COMMENT, "hw: Zeilenkommentar", NULL);
    Has(AVIBE_LANG_HOLLYWOOD, 0, "a = 1 /* x", 6, AVIBE_TOK_COMMENT, "hw: Blockkommentar offen", &st);
    Has(AVIBE_LANG_HOLLYWOOD, st, "y */ Print", 0, AVIBE_TOK_COMMENT, "hw: Blockkommentar Fortsetzung", &st);
    if (st != 0) { printf("FEHLER: hw: Zustand nach Blockende nicht 0\n"); fails++; }
    Has(AVIBE_LANG_HOLLYWOOD, 0, "a$ = [[html", 5, AVIBE_TOK_STRING, "hw: [[ offen", &st);
    Has(AVIBE_LANG_HOLLYWOOD, st, "x ]] Print", 0, AVIBE_TOK_STRING, "hw: [[ Fortsetzung", &st);
    if (st != 0) { printf("FEHLER: hw: Zustand nach ]] nicht 0\n"); fails++; }
    Has(AVIBE_LANG_HOLLYWOOD, 0, "a$ = \"x\\", 5, AVIBE_TOK_STRING, "hw: String-Fortsetzung", &st);
    Has(AVIBE_LANG_HOLLYWOOD, st, "y\" Print", 0, AVIBE_TOK_STRING, "hw: String-Fortsetzung Ende", &st);
    if (st != 0) { printf("FEHLER: hw: Zustand nach String nicht 0\n"); fails++; }

    Has(AVIBE_LANG_C, 0, "struct ExecIFace *IExec;", 7, AVIBE_TOK_TYPE, "c: IFace-Typ", NULL);
    Has(AVIBE_LANG_C, 0, "x = MUIA_Window_Title;", 4, AVIBE_TOK_CONSTANT, "c: MUIA_-Tag", NULL);
    Has(AVIBE_LANG_C, 0, "x = WA_Title;", 4, AVIBE_TOK_CONSTANT, "c: WA_-Tag", NULL);
    Has(AVIBE_LANG_C, 0, "VGroup, Child,", 0, AVIBE_TOK_FUNCTION, "c: MUI-Baumakro", NULL);
    Has(AVIBE_LANG_C, 0, "Window *w;", 0, AVIBE_TOK_TYPE, "c: Window-Typ", NULL);

    if (AvibeHighlightLanguageFromName("Help/Avibe.guide") != AVIBE_LANG_GUIDE) { printf("FEHLER: .guide\n"); fails++; }
    if (AvibeHighlightLanguageFromName("index.HTML") != AVIBE_LANG_HTML) { printf("FEHLER: .html\n"); fails++; }

    if (AvibeHighlightLanguageFromName("test.HWS") != AVIBE_LANG_HOLLYWOOD) { printf("FEHLER: .hws\n"); fails++; }

    printf(fails ? "%d Fehler\n" : "alle Pruefungen bestanden\n", fails);
    return fails != 0;
}
