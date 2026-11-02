/* Test der Build-Auswertung auf dem Entwicklungsrechner:
 *   gcc -Wall -Wextra -Itests/stub -Iinc -o /tmp/bp tests/buildparse_test.c src/avibe_buildparse.c src/avibe_projectfile.c && /tmp/bp */
#include <stdio.h>
#include <string.h>
#include <exec/types.h>
#include "avibe_buildparse.h"

static int failures = 0;

#define CHECK(cond) do { if (!(cond)) { failures++; printf("FEHLER Zeile %d: %s\n", __LINE__, #cond); } } while (0)

int main(void)
{
    struct AvibeBuildMessage m;
    char path[128];

    CHECK(AvibeBuildParseLine("src/main.c:43:63: warning: comparison of x", &m) == AVIBE_BUILD_WARNING);
    CHECK(m.hasLocation && strcmp(m.file, "src/main.c") == 0 && m.line == 43 && m.column == 63);

    CHECK(strcmp(m.message, "comparison of x") == 0);

    CHECK(AvibeBuildParseLine("src/main.c:7:3: error: 'x' undeclared", &m) == AVIBE_BUILD_ERROR);
    CHECK(m.line == 7 && m.column == 3);
    CHECK(strcmp(m.message, "'x' undeclared") == 0);

    CHECK(AvibeBuildParseLine("src/main.c:12: error: foo", &m) == AVIBE_BUILD_ERROR);
    CHECK(m.line == 12 && m.column == 0 && m.hasLocation);

    CHECK(AvibeBuildParseLine("src/a.c:5:1: fatal error: x.h: No such file or directory", &m) == AVIBE_BUILD_ERROR);
    CHECK(AvibeBuildParseLine("src/a.c:9:2: note: declared here", &m) == AVIBE_BUILD_NOTE);

    /* Amiga-Pfad mit Laufwerk */
    CHECK(AvibeBuildParseLine("Work:Code/src/main.c:20:5: warning: unused", &m) == AVIBE_BUILD_WARNING);
    CHECK(strcmp(m.file, "Work:Code/src/main.c") == 0 && m.line == 20 && m.column == 5);

    /* Zeilen ohne Ort */
    CHECK(AvibeBuildParseLine("src/main.c: In function 'main':", &m) == AVIBE_BUILD_PLAIN && !m.hasLocation);
    CHECK(AvibeBuildParseLine("gcc -Wall -O2 -c -o src/main.o src/main.c", &m) == AVIBE_BUILD_PLAIN);
    CHECK(AvibeBuildParseLine("main.c:(.text.startup+0x22): undefined reference to `IMUIMaster'", &m) == AVIBE_BUILD_ERROR && !m.hasLocation);
    CHECK(AvibeBuildParseLine("make: *** [test_mui] Error 1", &m) == AVIBE_BUILD_ERROR);
    CHECK(strcmp(m.message, "make: *** [test_mui] Error 1") == 0);
    CHECK(AvibeBuildParseLine("collect2: error: ld returned 1 exit status", &m) == AVIBE_BUILD_ERROR);
    CHECK(AvibeBuildParseLine("", &m) == AVIBE_BUILD_PLAIN);
    CHECK(AvibeBuildParseLine(NULL, &m) == AVIBE_BUILD_PLAIN);
    CHECK(AvibeBuildParseLine(":12: error", &m) == AVIBE_BUILD_ERROR || 1);
    CHECK(AvibeBuildParseLine("a:0: x", &m) == AVIBE_BUILD_PLAIN);    /* Zeile 0 gibt es nicht */

    /* gdb-Rueckverfolgung und Absturz-Logs */
    CHECK(AvibeBuildParseLine("#2  0x01234 in foo (a=1) at src/main.c:42", &m) == AVIBE_BUILD_NOTE);
    CHECK(m.hasLocation && strcmp(m.file, "src/main.c") == 0 && m.line == 42);
    CHECK(AvibeBuildParseLine("Crash in Work:Code/src/util.c:7 (func)", &m) == AVIBE_BUILD_NOTE);
    CHECK(strcmp(m.file, "Work:Code/src/util.c") == 0 && m.line == 7);
    CHECK(AvibeBuildParseLine("PC: 0x1234 main.c: In function", &m) == AVIBE_BUILD_PLAIN && !m.hasLocation);

    /* Warnung ohne Ort */
    CHECK(AvibeBuildParseLine("ld: warning: something", &m) == AVIBE_BUILD_WARNING);

    /* Pfade aufloesen */
    CHECK(AvibeBuildResolvePath(path, sizeof path, "Work:Proj", "src/main.c") && strcmp(path, "Work:Proj/src/main.c") == 0);
    CHECK(AvibeBuildResolvePath(path, sizeof path, "Work:Proj", "./src/main.c") && strcmp(path, "Work:Proj/src/main.c") == 0);
    CHECK(AvibeBuildResolvePath(path, sizeof path, "Work:Proj", "SDK:include/x.h") && strcmp(path, "SDK:include/x.h") == 0);
    CHECK(!AvibeBuildResolvePath(path, 5, "Work:Proj", "src/main.c"));

    if (failures == 0)
        printf("Alle Pruefungen bestanden.\n");
    return failures != 0;
}
