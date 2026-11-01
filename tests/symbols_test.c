/* Test der Symbolsuche auf dem Entwicklungsrechner:
 *   gcc -Wall -Wextra -Itests/stub -Ilibrary/include -o /tmp/sym tests/symbols_test.c \
 *       library/src/avibe_highlight.c library/src/avibe_symbols.c && /tmp/sym
 * Ohne Argument laufen die eingebauten Pruefungen; mit Dateiname wird die
 * Fundliste der Datei ausgegeben (Sprache nach Dateiname). */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <exec/types.h>
#include "avibe_highlight.h"
#include "avibe_symbols.h"

static int failures = 0;

/* Fundliste als Text "F:name@zeile S:... Y:..." */
static void Format(ULONG lang, const char *text, char *buf, size_t size)
{
    struct AvibeSymbol sym[256];
    ULONG n = 0, total, i;
    size_t used = 0;

    total = AvibeScanSymbols(lang, text, (ULONG)strlen(text), sym, 256, &n);
    buf[0] = 0;
    for (i = 0; i < n; i++)
    {
        char k = sym[i].kind == AVIBE_SYM_FUNCTION ? 'F' :
                 sym[i].kind == AVIBE_SYM_STRING ? 'S' : 'Y';
        int w = snprintf(buf + used, size - used, "%s%c:%s@%u", i ? " " : "",
                         k, sym[i].name, sym[i].line);
        if (w < 0 || (size_t)w >= size - used)
            break;
        used += (size_t)w;
    }
    if (total != n)
        snprintf(buf + used, size - used, " (total %u)", total);
}

static void Check(const char *name, ULONG lang, const char *text,
                  const char *expect)
{
    char got[4096];

    Format(lang, text, got, sizeof got);
    if (strcmp(got, expect) != 0)
    {
        failures++;
        printf("FEHLER %s\n  erwartet: %s\n  erhalten: %s\n", name, expect, got);
    }
}

static int Dump(const char *file)
{
    FILE *f = fopen(file, "rb");
    static char buf[1 << 22];
    size_t n;
    struct AvibeSymbol *sym = malloc(sizeof(*sym) * 20000);
    ULONG cnt = 0, i, lang = AvibeHighlightLanguageFromName(file);

    if (f == NULL) return 1;
    n = fread(buf, 1, sizeof buf, f);
    fclose(f);
    AvibeScanSymbols(lang, buf, (ULONG)n, sym, 20000, &cnt);
    for (i = 0; i < cnt; i++)
        printf("%c %5u %-3u %s\n", sym[i].kind == 1 ? 'F' : sym[i].kind == 2 ? 'S' : 'Y',
               sym[i].line, sym[i].column, sym[i].name);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc > 1)
        return Dump(argv[1]);

    Check("c-funktion", AVIBE_LANG_C,
          "#include <stdio.h>\n#define MAX 5\nstatic int add(int a, int b)\n{\n  return a + b;\n}\n",
          "Y:MAX@2 F:add@3");
    Check("c-prototyp", AVIBE_LANG_C,
          "int add(int a, int b);\nvoid run(void);\n", "");
    Check("c-aufruf-in-funktion", AVIBE_LANG_C,
          "void run(void)\n{\n  helper(1);\n  printf(\"hallo\");\n}\n",
          "F:run@1 S:hallo@4");
    Check("c-struct-typedef", AVIBE_LANG_C,
          "struct Node\n{\n  int x;\n};\ntypedef struct Node NodeT;\nenum Color { RED, GREEN };\n",
          "Y:Node@1 Y:NodeT@5 Y:Color@6");
    Check("c-typedef-anonym", AVIBE_LANG_C,
          "typedef struct\n{\n  int a;\n} Point;\n", "Y:Point@4");
    Check("c-kommentar", AVIBE_LANG_C,
          "/* int fake(void) { */\n// int fake2(void) {\nint real(void)\n{\n}\n",
          "F:real@3");
    Check("c-makro-fortsetzung", AVIBE_LANG_C,
          "#define BIG(x) \\\n  do_it(x) { \\\n  }\nint f(void)\n{\n}\n",
          "Y:BIG@1 F:f@4");
    Check("c-makro-funktion", AVIBE_LANG_C,
          "DISPATCHER(MyDispatch)\n{\n}\nHOOKPROTONHNO(Func, ULONG, struct Hook *h)\n{\n}\nint X(void)\n{\n}\n",
          "F:MyDispatch@1 F:Func@4 F:X@7");
    Check("c-extern-c", AVIBE_LANG_C,
          "extern \"C\" {\nint f(void)\n{\n}\n}\nint g(void)\n{\n}\n",
          "F:f@2 F:g@6");
    Check("c-zuweisung-keine-funktion", AVIBE_LANG_C,
          "int (*fp)(int) = foo;\nstruct S s = { 1 };\nint g(void)\n{\n}\n",
          "F:g@3");
    Check("c-string-leer", AVIBE_LANG_C, "char *a = \"\";\nchar *b = \"x y\";\n",
          "S:x y@2");
    Check("shell", AVIBE_LANG_SHELL,
          "; Kommentar\nalias ll list\nsetenv SAVE Foo \"bar\"\nlab ende\necho \"hi\"\n",
          "Y:ll@2 Y:Foo@3 S:bar@3 F:ende@4 S:hi@5");
    Check("rexx", AVIBE_LANG_REXX,
          "/* x */\nsay \"hallo\"\nstart: procedure\n  return 1\n",
          "S:hallo@2 F:start@3");
    Check("make", AVIBE_LANG_MAKE,
          "CC = gcc\nCFLAGS := -O2\nall: prog\n\nprog: a.o b.o\n\t$(CC) -o $@ $^\n.PHONY: all\n",
          "Y:CC@1 Y:CFLAGS@2 F:all@3 F:prog@5");
    Check("asm", AVIBE_LANG_ASM,
          "start:\n  move.l d0,d1\nloop\n  rts\nSIZE equ 4\n",
          "F:start@1 F:loop@3 Y:SIZE@5");
    Check("lua", AVIBE_LANG_LUA,
          "function foo(a)\nend\nlocal function bar()\nend\nlimit = 5\nbaz = function() end\n",
          "F:foo@1 F:bar@3 Y:limit@5 F:baz@6");
    Check("python", AVIBE_LANG_PYTHON,
          "import os\nVERSION = 2\nif VERSION == 2:\n    pass\ndef foo(a):\n    return u'abc'\nclass Bar(object):\n    def baz(self):\n        x = 1\n    \"\"\"doc\"\"\"\n",
          "Y:VERSION@2 F:foo@5 S:abc@6 Y:Bar@7 F:baz@8");
    Check("none", AVIBE_LANG_NONE, "int f(void){}\n", "");
    Check("leer", AVIBE_LANG_C, "", "");

    /* Grenzen: kleiner Ausgabepuffer, NULL-Puffer, CRLF, lange Namen */
    {
        struct AvibeSymbol one[1];
        ULONG cnt = 99, total;
        const char *t = "int a(void)\n{\n}\nint b(void)\n{\n}\nint c(void)\n{\n}\n";

        total = AvibeScanSymbols(AVIBE_LANG_C, t, (ULONG)strlen(t), one, 1, &cnt);
        if (total != 3 || cnt != 1) { failures++; printf("FEHLER puffer: total=%u cnt=%u\n", total, cnt); }
        total = AvibeScanSymbols(AVIBE_LANG_C, t, (ULONG)strlen(t), NULL, 0, NULL);
        if (total != 3) { failures++; printf("FEHLER null-puffer: total=%u\n", total); }
    }
    Check("crlf", AVIBE_LANG_C, "int f(void)\r\n{\r\n}\r\n", "F:f@1");
    {
        char longname[200], text[400], got[1024];
        struct AvibeSymbol s[2];
        ULONG cnt = 0;

        memset(longname, 'a', 150);
        longname[150] = 0;
        snprintf(text, sizeof text, "int %s(void)\n{\n}\n", longname);
        AvibeScanSymbols(AVIBE_LANG_C, text, (ULONG)strlen(text), s, 2, &cnt);
        if (cnt != 1 || s[0].length != 150 || strlen(s[0].name) != AVIBE_SYM_NAMELEN - 1)
        { failures++; printf("FEHLER langer Name: cnt=%u len=%u\n", cnt, s[0].length); }
        (void)got;
    }

    if (failures == 0)
        printf("Alle Pruefungen bestanden.\n");
    return failures != 0;
}
