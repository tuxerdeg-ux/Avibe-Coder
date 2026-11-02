/* Aufruf: gcc -Wall -Wextra -Itests/stub/editcmd -Iinc -o /tmp/defindex_test tests/defindex_test.c src/avibe_defindex.c && /tmp/defindex_test */
#include <stdio.h>
#include <string.h>
#include "avibe_defindex.h"

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL %d: %s\n", __LINE__, #c); fails++; } } while (0)

static const struct AvibeDefEntry *One(struct AvibeDefIndex *idx, const char *name, UWORD kind, ULONG line)
{
    const struct AvibeDefEntry *hits[8];
    ULONG n = AvibeDefIndexFind(idx, name, hits, 8), i;

    for (i = 0; i < n; i++)
        if (hits[i]->kind == kind && (line == 0 || hits[i]->line == line))
            return hits[i];
    printf("fehlt: %s kind %d line %lu\n", name, kind, (unsigned long)line);
    fails++;
    return NULL;
}

int main(void)
{
    static const char src[] =
        "#ifndef X\n"
        "#define MAX_THINGS 10\n"
        "#  define MyMacro(a, b) ((a)+(b))\n"
        "/* struct Hidden { */\n"
        "struct Point\n{\n    int x;\n};\n"
        "struct Fwd;\n"
        "struct Node *next_node(struct Node *n);\n"
        "typedef struct Foo\n{\n    int a;\n} FooType;\n"
        "typedef unsigned long ULONG2;\n"
        "typedef void (*Callback)(int);\n"
        "enum Color { RED };\n"
        "ULONG APICALL AllocThing(ULONG size, ULONG flags);\n"
        "static int helper(void)\n{\n    if (x) { return foo(1); }\n    return 0;\n}\n"
        "struct ExecIFace\n{\n    APTR APICALL (*AllocVecTags)(ULONG size, ...);\n    void (*FreeVec)(APTR);\n};\n"
        "const char *s = \"fake(1)\";\n";
    static const char doc[] =
        "exec.library/AllocVecTags                exec.library/AllocVecTags\n"
        "   NAME\n      AllocVecTags\n\f"
        "exec.library/FreeVec                     exec.library/FreeVec\n";
    struct AvibeDefIndex idx;
    char names[16][AVIBE_DEF_NAMELEN];
    ULONG f, n;

    AvibeDefIndexInit(&idx);
    f = AvibeDefIndexAddFile(&idx, "test.h");
    AvibeDefIndexScan(&idx, f, src, (ULONG)strlen(src));

    One(&idx, "MAX_THINGS", AVIBE_DEF_MACRO, 2);
    One(&idx, "MyMacro", AVIBE_DEF_MACRO, 3);
    One(&idx, "Point", AVIBE_DEF_TYPE, 5);
    One(&idx, "Foo", AVIBE_DEF_TYPE, 0);
    One(&idx, "FooType", AVIBE_DEF_TYPE, 14);
    One(&idx, "ULONG2", AVIBE_DEF_TYPE, 0);
    One(&idx, "Callback", AVIBE_DEF_TYPE, 0);
    One(&idx, "Color", AVIBE_DEF_TYPE, 0);
    One(&idx, "AllocThing", AVIBE_DEF_FUNCTION, 0);
    One(&idx, "next_node", AVIBE_DEF_FUNCTION, 0);
    One(&idx, "helper", AVIBE_DEF_FUNCTION, 0);
    One(&idx, "AllocVecTags", AVIBE_DEF_FUNCTION, 0);
    One(&idx, "FreeVec", AVIBE_DEF_FUNCTION, 0);

    {
        const struct AvibeDefEntry *hits[4];

        CHECK(AvibeDefIndexFind(&idx, "Hidden", hits, 4) == 0);      /* im Kommentar */
        CHECK(AvibeDefIndexFind(&idx, "foo", hits, 4) == 0);          /* Aufruf im Rumpf */
        CHECK(AvibeDefIndexFind(&idx, "if", hits, 4) == 0);
        CHECK(AvibeDefIndexFind(&idx, "fake", hits, 4) == 0);         /* in Zeichenkette */
        CHECK(AvibeDefIndexFind(&idx, "Fwd", hits, 4) == 0);          /* nur Vorwaertsdeklaration */
    }

    n = AvibeDefIndexComplete(&idx, "Alloc", names, 16);
    CHECK(n == 2 && !strcmp(names[0], "AllocThing") && !strcmp(names[1], "AllocVecTags"));
    n = AvibeDefIndexComplete(&idx, "Foo", names, 16);
    CHECK(n == 1 && !strcmp(names[0], "FooType"));      /* "Foo" selbst ist kein Kandidat */

    f = AvibeDefIndexAddFile(&idx, "exec.doc");
    AvibeDefIndexScanDoc(&idx, f, doc, (ULONG)strlen(doc));
    One(&idx, "AllocVecTags", AVIBE_DEF_DOC, 1);
    One(&idx, "FreeVec", AVIBE_DEF_DOC, 4);
    n = AvibeDefIndexComplete(&idx, "Free", names, 16);
    CHECK(n == 1 && !strcmp(names[0], "FreeVec"));

    {
        struct AvibeDefIndex w;
        static const char words[] = "alpha beta_1 alpha alp x alphabet";

        AvibeDefIndexInit(&w);
        f = AvibeDefIndexAddFile(&w, "doc");
        AvibeDefIndexAddWords(&w, f, words, (ULONG)strlen(words), 3, 100);
        n = AvibeDefIndexComplete(&w, "alp", names, 16);
        CHECK(n == 2 && !strcmp(names[0], "alpha") && !strcmp(names[1], "alphabet"));
        AvibeDefIndexFree(&w);
    }

    AvibeDefIndexFree(&idx);
    printf("%d Fehler\n", fails);
    return fails != 0;
}
