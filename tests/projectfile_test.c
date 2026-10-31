/* Test der reinen Projekt-Hilfsfunktionen auf dem Entwicklungsrechner:
 *   gcc -Wall -Wextra -Itests/stub -Iinc -o /tmp/pf tests/projectfile_test.c src/avibe_projectfile.c && /tmp/pf */
#include <stdio.h>
#include <string.h>
#include <exec/types.h>
#include "avibe_projectfile.h"

static int failures = 0;

#define CHECK(cond) do { if (!(cond)) { failures++; printf("FEHLER Zeile %d: %s\n", __LINE__, #cond); } } while (0)

int main(void)
{
    struct AvibeProjectInfo info;
    char buf[256];
    const char *t;

    t = "name=Mein Projekt\nmake=make dev\nunbekannt=1\n";
    AvibeProjectInfoParse(&info, t, (ULONG)strlen(t));
    CHECK(strcmp(info.name, "Mein Projekt") == 0);
    CHECK(strcmp(info.make, "make dev") == 0);

    t = "name = x\r\nmake=a=b  \r\n";   /* Leerzeichen vor '=' gehoert zum Schluessel */
    AvibeProjectInfoParse(&info, t, (ULONG)strlen(t));
    CHECK(info.name[0] == '\0');
    CHECK(strcmp(info.make, "a=b") == 0);

    AvibeProjectInfoParse(&info, "", 0);
    CHECK(info.name[0] == '\0' && info.make[0] == '\0');
    AvibeProjectInfoParse(&info, NULL, 0);
    CHECK(info.name[0] == '\0');

    t = "make=ohne Zeilenende";
    AvibeProjectInfoParse(&info, t, (ULONG)strlen(t));
    CHECK(strcmp(info.make, "ohne Zeilenende") == 0);

    /* lange Werte werden gekuerzt, nie ueber das Feld hinaus */
    {
        char longText[1000];
        memset(longText, 'x', sizeof longText);
        memcpy(longText, "name=", 5);
        longText[999] = '\0';
        AvibeProjectInfoParse(&info, longText, (ULONG)strlen(longText));
        CHECK(strlen(info.name) == AVIBE_PROJECT_NAMELEN - 1);
    }

    /* Schreiben und wieder lesen */
    strcpy(info.name, "Test");
    strcpy(info.make, "make -j4");
    CHECK(AvibeProjectInfoFormat(&info, buf, sizeof buf) == strlen(buf));
    CHECK(strcmp(buf, "name=Test\nmake=make -j4\n") == 0);
    {
        struct AvibeProjectInfo back;
        AvibeProjectInfoParse(&back, buf, (ULONG)strlen(buf));
        CHECK(strcmp(back.name, "Test") == 0 && strcmp(back.make, "make -j4") == 0);
    }
    /* Projektsuche und Dateioperationen */
    CHECK(AvibeProjectSkipSearchName("main.o") && AvibeProjectSkipSearchName("a.d"));
    CHECK(AvibeProjectSkipSearchName("x.info") && AvibeProjectSkipSearchName("main.c.bak"));
    CHECK(AvibeProjectSkipSearchName("build.log") && !AvibeProjectSkipSearchName("main.c"));
    CHECK(!AvibeProjectSkipSearchName("Makefile"));
    CHECK(AvibeProjectValidName("main.c") && AvibeProjectValidName("Mein Ordner"));
    CHECK(!AvibeProjectValidName("") && !AvibeProjectValidName(".") && !AvibeProjectValidName(".."));
    CHECK(!AvibeProjectValidName("a/b") && !AvibeProjectValidName("a:b") && !AvibeProjectValidName("a#b"));
    CHECK(!AvibeProjectValidName(" a") && !AvibeProjectValidName("a ") && !AvibeProjectValidName("a\tb"));
    CHECK(!AvibeProjectValidName("a?b") && !AvibeProjectValidName("a*b") && !AvibeProjectValidName("a%b"));
    {
        char long101[102];

        memset(long101, 'x', 101);
        long101[101] = '\0';
        CHECK(!AvibeProjectValidName(long101));
        long101[100] = '\0';
        CHECK(AvibeProjectValidName(long101));
    }
    CHECK(AvibeProjectIsInside("Work:Proj/src/main.c", "Work:Proj"));
    CHECK(AvibeProjectIsInside("work:proj/src", "Work:Proj/"));
    CHECK(!AvibeProjectIsInside("Work:Proj", "Work:Proj"));
    CHECK(!AvibeProjectIsInside("Work:ProjX/a", "Work:Proj"));
    CHECK(AvibeProjectIsInside("Work:a", "Work:"));
    CHECK(!AvibeProjectIsInside("Work:a", ""));
    {
        char parent[64];

        AvibeProjectParentPath(parent, sizeof parent, "Work:Proj/src/main.c");
        CHECK(strcmp(parent, "Work:Proj/src") == 0);
        AvibeProjectParentPath(parent, sizeof parent, "Work:Proj");
        CHECK(strcmp(parent, "Work:") == 0);
        AvibeProjectParentPath(parent, sizeof parent, "Work:Proj/");
        CHECK(strcmp(parent, "Work:") == 0);
        AvibeProjectParentPath(parent, sizeof parent, "Proj/src");
        CHECK(strcmp(parent, "Proj") == 0);
        AvibeProjectParentPath(parent, 5, "Work:Proj/src/main.c");
        CHECK(strlen(parent) == 4);
    }
    CHECK(strcmp(AvibeProjectBaseName("Work:Proj/src/main.c"), "main.c") == 0);
    CHECK(strcmp(AvibeProjectBaseName("Work:Proj"), "Proj") == 0);
    CHECK(strcmp(AvibeProjectBaseName("main.c"), "main.c") == 0);

    /* compiler= und stdflags= */
    {
        struct AvibeProjectInfo back;
        const char *t2 = "name=X\nmake=make\ncompiler=ppc-amigaos-gcc\nstdflags=-O0 -g\n";

        AvibeProjectInfoParse(&back, t2, (ULONG)strlen(t2));
        CHECK(strcmp(back.compiler, "ppc-amigaos-gcc") == 0);
        CHECK(strcmp(back.stdflags, "-O0 -g") == 0);
        CHECK(AvibeProjectInfoFormat(&back, buf, sizeof buf) == strlen(buf));
        CHECK(strstr(buf, "compiler=ppc-amigaos-gcc\n") != NULL);
        CHECK(strstr(buf, "stdflags=-O0 -g\n") != NULL);
    }
    {
        char small[8];
        ULONG n = AvibeProjectInfoFormat(&info, small, sizeof small);
        CHECK(n < sizeof small && strlen(small) == n);
    }

    /* Sortierung */
    CHECK(AvibeProjectNameCompare("src", TRUE, "Makefile", FALSE) < 0);
    CHECK(AvibeProjectNameCompare("Makefile", FALSE, "src", TRUE) > 0);
    CHECK(AvibeProjectNameCompare("alpha", FALSE, "Beta", FALSE) < 0);
    CHECK(AvibeProjectNameCompare("Beta", FALSE, "alpha", FALSE) > 0);
    CHECK(AvibeProjectNameCompare("a", FALSE, "ab", FALSE) < 0);
    CHECK(AvibeProjectNameCompare("ab", FALSE, "a", FALSE) > 0);
    CHECK(AvibeProjectNameCompare("x", FALSE, "x", FALSE) == 0);

    /* Namen, die nicht gezeigt werden */
    CHECK(AvibeProjectSkipName("Avibe.info"));
    CHECK(AvibeProjectSkipName("src.INFO"));
    CHECK(!AvibeProjectSkipName("info"));
    CHECK(!AvibeProjectSkipName("main.c"));
    CHECK(AvibeProjectSkipName("main.o"));
    CHECK(AvibeProjectSkipName("main.D"));
    CHECK(!AvibeProjectSkipName("old"));
    CHECK(!AvibeProjectSkipName("Makefile"));
    CHECK(AvibeProjectSkipName(".info"));   /* genau ".info" ist ein Icon */

    /* Pfade */
    CHECK(AvibeProjectJoinPath(buf, sizeof buf, "Work:Code", "main.c") && strcmp(buf, "Work:Code/main.c") == 0);
    CHECK(AvibeProjectJoinPath(buf, sizeof buf, "Work:", "main.c") && strcmp(buf, "Work:main.c") == 0);
    CHECK(AvibeProjectJoinPath(buf, sizeof buf, "Work:Code/", "x") && strcmp(buf, "Work:Code/x") == 0);
    CHECK(AvibeProjectJoinPath(buf, sizeof buf, "", "x") && strcmp(buf, "x") == 0);
    {
        char tiny[8];
        CHECK(!AvibeProjectJoinPath(tiny, sizeof tiny, "Work:Code", "main.c"));
    }

    AvibeProjectFolderName(buf, sizeof buf, "Work:Code/Avibe");
    CHECK(strcmp(buf, "Avibe") == 0);
    AvibeProjectFolderName(buf, sizeof buf, "Work:Code/Avibe/");
    CHECK(strcmp(buf, "Avibe") == 0);
    AvibeProjectFolderName(buf, sizeof buf, "Work:");
    CHECK(strcmp(buf, "Work") == 0);
    AvibeProjectFolderName(buf, sizeof buf, "Projekt");
    CHECK(strcmp(buf, "Projekt") == 0);
    {
        char tiny[4];
        AvibeProjectFolderName(tiny, sizeof tiny, "Work:Langername");
        CHECK(strlen(tiny) == 3);
    }

    if (failures == 0)
        printf("Alle Pruefungen bestanden.\n");
    /* Import: Ausschlussliste, Kandidaten, main() */
    CHECK(AvibeProjectIsExcluded("tests", "tests"));
    CHECK(AvibeProjectIsExcluded("tests/stub/a.c", "lib, TESTS ,x"));
    CHECK(AvibeProjectIsExcluded("lib/old/a.c", "lib/old"));
    CHECK(!AvibeProjectIsExcluded("testsuite/a.c", "tests"));
    CHECK(!AvibeProjectIsExcluded("lib/new/a.c", "lib/old"));
    CHECK(!AvibeProjectIsExcluded("src/a.c", ""));
    CHECK(AvibeProjectIsExcluded("a/b", "a/b/"));
    CHECK(AvibeProjectIsExcludeCandidate("Tests") && AvibeProjectIsExcludeCandidate("docs"));
    CHECK(!AvibeProjectIsExcludeCandidate("src") && !AvibeProjectIsExcludeCandidate("testing"));
    {
        const char *a = "int main(int argc, char **argv)\n{\n return 0;\n}\n";
        const char *b = "static int domain(void);\nvoid  main (void)\n";
        const char *c = "int remain(void) { return 1; }\nint x = main_loop(1);\n";
        CHECK(AvibeProjectHasMain(a, (ULONG)strlen(a)));
        CHECK(AvibeProjectHasMain(b, (ULONG)strlen(b)));
        CHECK(!AvibeProjectHasMain(c, (ULONG)strlen(c)));
        CHECK(!AvibeProjectHasMain("", 0));
    }
    {
        struct AvibeProjectInfo ex;
        char buf[AVIBE_PROJECT_INFOTEXT];
        ULONG n;

        memset(&ex, 0, sizeof ex);
        strcpy(ex.name, "X"); strcpy(ex.make, "make");
        strcpy(ex.exclude, "tests,library");
        n = AvibeProjectInfoFormat(&ex, buf, sizeof buf);
        CHECK(strstr(buf, "exclude=tests,library") != NULL);
        memset(&ex, 0, sizeof ex);
        AvibeProjectInfoParse(&ex, buf, n);
        CHECK(strcmp(ex.exclude, "tests,library") == 0);
    }

    {
        char parts[4][16];
        ULONG n = AvibeProjectSplitList(" a/b/ ,, c ,verylongentryname12345,d", &parts[0][0], 16, 4);

        CHECK(n == 3);
        CHECK(strcmp(parts[0], "a/b") == 0 && strcmp(parts[1], "c") == 0 &&
              strcmp(parts[2], "d") == 0);
        CHECK(AvibeProjectSplitList("", &parts[0][0], 16, 4) == 0);
        CHECK(AvibeProjectSplitList(NULL, &parts[0][0], 16, 4) == 0);
    }

    return failures != 0;
}
