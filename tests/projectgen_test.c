/* Test des Projektgenerators auf dem Entwicklungsrechner:
 *   gcc -Wall -Wextra -Itests/stub -Iinc -o /tmp/pg tests/projectgen_test.c src/avibe_projectgen.c src/avibe_projectfile.c \
 *       src/avibe_toolchain.c src/avibe_msg.c tests/stub/locale_stub.c && /tmp/pg [ausgabeordner]
 * Mit Ausgabeordner schreibt der Test die erzeugten Dateien dorthin (zum
 * Uebersetzen von Hand). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <exec/types.h>
#include "avibe_projectgen.h"

static int failures = 0;

#define CHECK(cond) do { if (!(cond)) { failures++; printf("FEHLER Zeile %d: %s\n", __LINE__, #cond); } } while (0)

static void WriteFile(const char *dir, const char *path, const char *text)
{
    char full[512];
    FILE *f;

    snprintf(full, sizeof full, "%s/%s", dir, path);
    f = fopen(full, "w");
    if (f != NULL)
    {
        fputs(text, f);
        fclose(f);
    }
}

int main(int argc, char **argv)
{
    char target[64], big[8192], path[128], src[16384];
    struct AvibeProjectInfo info;
    const char *sources[2] = { "src/main.c", "src/util.c" };
    ULONG n, t;

    AvibeGenTargetName(target, sizeof target, "Mein Projekt-2");
    CHECK(strcmp(target, "Mein_Projekt_2") == 0);
    AvibeGenTargetName(target, sizeof target, "3d");
    CHECK(strcmp(target, "p3d") == 0);
    AvibeGenTargetName(target, sizeof target, "***");
    CHECK(strcmp(target, "projekt") == 0);
    AvibeGenTargetName(target, sizeof target, "");
    CHECK(strcmp(target, "projekt") == 0);
    AvibeGenTargetName(target, 4, "abcdef");
    CHECK(strcmp(target, "abc") == 0);

    CHECK(AvibeTemplateFromKey("mui") == AVIBE_TEMPLATE_MUI);
    CHECK(AvibeTemplateFromKey("xyz") == -1);
    CHECK(AvibeTemplateFromKey(NULL) == -1);
    CHECK(strcmp(AvibeTemplateKey(AVIBE_TEMPLATE_LIB), "lib") == 0);

    memset(&info, 0, sizeof info);
    strcpy(info.name, "Demo");
    strcpy(info.type, "shell");
    strcpy(info.cflags, "-DFOO=1");
    n = AvibeGenMakefile(&info, NULL, sources, 2, big, sizeof big);
    CHECK(n > 0 && n == strlen(big));
    CHECK(AvibeGenIsGeneratedMakefile(big, n));
    CHECK(strstr(big, "TARGET := Demo\n") != NULL);
    CHECK(strstr(big, "SRC := src/main.c src/util.c\n") != NULL);
    CHECK(strstr(big, "-Iinc -MMD -MP -DFOO=1\n") != NULL);
    CHECK(strstr(big, "\t$(CC) -o $@ $(OBJ) $(LDFLAGS)\n") != NULL);
    CHECK(strstr(big, "%.o: %.c\n\t$(CC) $(CFLAGS) -c -o $@ $<") != NULL);
    CHECK(strstr(big, "-include Makefile.user") != NULL);
    CHECK(strstr(big, "RM := Delete\n") != NULL);
    CHECK(strstr(big, "-$(RM) $(OBJ) $(OBJ:.o=.d) $(TARGET) $(RMFLAGS)") != NULL);
    CHECK(strstr(big, "rm ") == NULL);
    CHECK(strstr(big, "RM := Delete\n") != NULL);
    CHECK(strstr(big, "\t-$(RM) $(OBJ) $(OBJ:.o=.d) $(TARGET) $(RMFLAGS)\n") != NULL);
    CHECK(strstr(big, "rm -f") == NULL);

    strcpy(info.type, "mui");
    n = AvibeGenMakefile(&info, NULL, sources, 2, big, sizeof big);
    CHECK(strstr(big, "LDFLAGS := -lauto\n") != NULL);
    strcpy(info.ldflags, "-lm");
    n = AvibeGenMakefile(&info, NULL, sources, 2, big, sizeof big);
    CHECK(strstr(big, "LDFLAGS := -lauto -lm\n") != NULL);
    info.ldflags[0] = '\0';
    strcpy(info.type, "shell");
    n = AvibeGenMakefile(&info, NULL, sources, 2, big, sizeof big);
    CHECK(strstr(big, "LDFLAGS :=\n") != NULL);

    strcpy(info.type, "lib");
    n = AvibeGenMakefile(&info, NULL, sources, 2, big, sizeof big);
    CHECK(strstr(big, "TARGET := libDemo.a\n") != NULL);
    CHECK(strstr(big, "ar rcs $@ $(OBJ)") != NULL);

    n = AvibeGenMakefile(&info, NULL, NULL, 0, big, sizeof big);
    CHECK(n > 0 && strstr(big, "Keine Quelldateien") != NULL);

    /* Compiler-Konfiguration */
    strcpy(info.type, "shell");
    n = AvibeGenMakefile(&info, NULL, sources, 2, big, sizeof big);
    CHECK(strstr(big, "CC := gcc\n") != NULL);
    CHECK(strstr(big, "CFLAGS := -Wall -Wextra -O2 -Iinc -MMD -MP -DFOO=1\n") != NULL);
    {
        struct AvibeToolchain tc;

        AvibeToolchainDefaults(&tc);
        strcpy(tc.compiler, "ppc-amigaos-gcc");
        strcpy(tc.stdFlags, "-O0 -g");
        strcpy(tc.incDir, "SDK:Include/include_h");
        strcpy(tc.libDir, "SDK:local/newlib/lib");
        n = AvibeGenMakefile(&info, &tc, sources, 2, big, sizeof big);
        CHECK(strstr(big, "CC := ppc-amigaos-gcc\n") != NULL);
        CHECK(strstr(big, "CFLAGS := -O0 -g -Iinc -MMD -MP -ISDK:Include/include_h -DFOO=1\n") != NULL);
        CHECK(strstr(big, "LDFLAGS := -LSDK:local/newlib/lib\n") != NULL);
        strcpy(info.type, "mui");
        n = AvibeGenMakefile(&info, &tc, sources, 2, big, sizeof big);
        CHECK(strstr(big, "LDFLAGS := -LSDK:local/newlib/lib -lauto\n") != NULL);
        strcpy(info.type, "shell");
        /* Projekt ueberschreibt Compiler und Optionen */
        strcpy(info.compiler, "clang");
        strcpy(info.stdflags, "-Os");
        n = AvibeGenMakefile(&info, &tc, sources, 2, big, sizeof big);
        CHECK(strstr(big, "CC := clang\n") != NULL);
        CHECK(strstr(big, "CFLAGS := -Os -Iinc") != NULL);
        info.compiler[0] = '\0';
        info.stdflags[0] = '\0';
        /* Pfad mit Leerzeichen wird eingeklammert */
        strcpy(tc.incDir, "Work:My SDK/include");
        n = AvibeGenMakefile(&info, &tc, sources, 2, big, sizeof big);
        CHECK(strstr(big, "-I\"Work:My SDK/include\"") != NULL);
    }

    /* zu kleiner Puffer: kein Absturz, Rueckgabe 0 */
    CHECK(AvibeGenMakefile(&info, NULL, sources, 2, big, 50) == 0);
    CHECK(AvibeGenMakefile(&info, NULL, sources, 2, big, 1) == 0);

    CHECK(!AvibeGenIsGeneratedMakefile("all:\n\techo\n", 12));
    CHECK(!AvibeGenIsGeneratedMakefile(NULL, 0));

    /* Vorlagen */
    for (t = 0; t < AVIBE_TEMPLATE_COUNT; t++)
    {
        ULONG i, count = AvibeGenSourceCount(t);

        for (i = 0; i < count; i++)
        {
            ULONG len = AvibeGenSource(t, i, "Mein \"Test\" %s", "Mein_Test",
                                       path, sizeof path, src, sizeof src);

            CHECK(len > 0 && len == strlen(src));
            CHECK(path[0] != '\0');
            CHECK(strstr(src, "Mein \"Test\"") == NULL);   /* Anfuehrungszeichen entfernt */
            CHECK(strchr(src, '\\') == NULL ||
                  strstr(src, "\\n") != NULL ||
                  strstr(src, "\\0$VER") != NULL);  /* nur "\n" und der VERSTAG */
            CHECK(strchr(src, '@') == NULL || t != AVIBE_TEMPLATE_AMILIB ||
                  strstr(src, "@T@") == NULL);       /* Platzhalter ersetzt */
            if (argc > 1)
            {
                char dirs[512];

                snprintf(dirs, sizeof dirs, "%s/%s", argv[1],
                         AvibeTemplateKey(t));
                mkdir(argv[1], 0755);
                mkdir(dirs, 0755);
                snprintf(dirs, sizeof dirs, "%s/%s/src", argv[1],
                         AvibeTemplateKey(t));
                mkdir(dirs, 0755);
                snprintf(dirs, sizeof dirs, "%s/%s/inc", argv[1],
                         AvibeTemplateKey(t));
                mkdir(dirs, 0755);
                snprintf(dirs, sizeof dirs, "%s/%s", argv[1],
                         AvibeTemplateKey(t));
                WriteFile(dirs, path, src);
            }
        }
    }
    {
        ULONG len = AvibeGenSource(AVIBE_TEMPLATE_MUI, 0, "x", "x", path,
                                   sizeof path, src, sizeof src);
        CHECK(len > 0 && strstr(src, "OpenLibrary(\"muimaster.library\"") != NULL);
        CHECK(strstr(src, "CloseLibrary(MUIMasterBase)") != NULL);
    }
    {
        struct AvibeProjectInfo pi;
        char prog[200];

        memset(&pi, 0, sizeof pi);
        snprintf(pi.name, sizeof pi.name, "Mein Projekt");
        snprintf(pi.type, sizeof pi.type, "shell");
        CHECK(AvibeGenProgramPath(&pi, "Work:Dev/Proj", prog, sizeof prog));
        CHECK(strcmp(prog, "Work:Dev/Proj/Mein_Projekt") == 0);
        snprintf(pi.target, sizeof pi.target, "hallo");
        CHECK(AvibeGenProgramPath(&pi, "Work:Dev/Proj/", prog, sizeof prog));
        CHECK(strcmp(prog, "Work:Dev/Proj/hallo") == 0);
        CHECK(!AvibeGenProgramPath(&pi, "Work:Dev/Proj", prog, 8));
        snprintf(pi.type, sizeof pi.type, "lib");
        CHECK(!AvibeGenProgramPath(&pi, "Work:Dev/Proj", prog, sizeof prog));
    }
    /* AmigaOS-Bibliothek */
    {
        ULONG i, len;

        CHECK(AvibeGenSourceCount(AVIBE_TEMPLATE_AMILIB) == 5);
        CHECK(AvibeTemplateFromKey("amilib") == AVIBE_TEMPLATE_AMILIB);
        for (i = 0; i < 5; i++)
        {
            len = AvibeGenSource(AVIBE_TEMPLATE_AMILIB, i, "Meine Lib",
                                 "mylib", path, sizeof path, src, sizeof src);
            CHECK(len > 0 && len == strlen(src));
            CHECK(strstr(src, "@") == NULL);
            if (i == 0)
            {
                CHECK(strcmp(path, "src/init.c") == 0);
                CHECK(strstr(src, "\"mylib.library\"") != NULL);
                CHECK(strstr(src, "struct MylibLibBase") != NULL);
                CHECK(strstr(src, "#include \"mylib_vectors.h\"") != NULL);
                CHECK(strstr(src, "(Tag)libInit") != NULL);
            }
            if (i == 1)
            {
                CHECK(strcmp(path, "src/mylib_main.c") == 0);
                CHECK(strstr(src, "_mylib_Add(struct MylibIFace *Self") != NULL);
            }
            if (i == 2)
            {
                CHECK(strcmp(path, "inc/mylib_rev.h") == 0);
                CHECK(strstr(src, "#ifndef MYLIB_REV_H") != NULL);
                CHECK(strstr(src, "\\0$VER: mylib.library 1.0") != NULL);
            }
            if (i == 3)
            {
                CHECK(strstr(src, "struct MylibIFace") != NULL);
                /* Aufruf ohne Self: der Compiler setzt den Zeiger selbst ein */
                CHECK(strstr(src, "IMylib->Add(2, 3)") != NULL);
                CHECK(strstr(src, "Add(IMylib") == NULL);
            }
            if (i == 4)
                CHECK(strstr(src, "_mylib_GetVersion,\n    (APTR)-1") != NULL);
        }
        CHECK(AvibeGenSource(AVIBE_TEMPLATE_AMILIB, 0, "x", "mylib", path,
                             sizeof path, src, 100) == 0);
        CHECK(AvibeGenSource(AVIBE_TEMPLATE_AMILIB, 5, "x", "mylib", path,
                             sizeof path, src, sizeof src) == 0);

        /* Makefile und Programmpfad */
        strcpy(info.type, "amilib");
        n = AvibeGenMakefile(&info, NULL, sources, 2, big, sizeof big);
        CHECK(strstr(big, "TARGET := Demo.library\n") != NULL);
        CHECK(strstr(big, "-MMD -MP -fno-tree-loop-distribute-patterns -DFOO=1\n") != NULL);
        CHECK(strstr(big, "$(CC) -nostartfiles -o $@ $(OBJ) $(LDFLAGS)") != NULL);
        CHECK(!AvibeGenProgramPath(&info, "Work:P", path, sizeof path));
    }
    CHECK(AvibeGenSourceCount(AVIBE_TEMPLATE_EMPTY) == 0);
    CHECK(AvibeGenSource(AVIBE_TEMPLATE_SHELL, 5, "x", "x", path, sizeof path,
                         src, sizeof src) == 0);
    CHECK(AvibeGenSource(AVIBE_TEMPLATE_MUI, 0, "x", "x", path, sizeof path,
                         src, 20) == 0);

    if (failures == 0)
        printf("Alle Pruefungen bestanden.\n");
    /* Import: Makefile mit Include-Ordnern, Hilfsfunktionen */
    {
        struct AvibeProjectInfo imp;
        const char *isrc[] = { "main.c", "lib/util.c" };
        const char *idirs[] = { ".", "lib/inc" };
        char mk[4096];
        ULONG len;

        memset(&imp, 0, sizeof imp);
        strcpy(imp.name, "Fremd");
        strcpy(imp.type, AVIBE_TYPE_IMPORT);
        len = AvibeGenMakefileEx(&imp, NULL, isrc, 2, idirs, 2, mk, sizeof mk);
        CHECK(len > 0);
        CHECK(AvibeGenIsGeneratedMakefile(mk, len));
        CHECK(strstr(mk, "-I. -Ilib/inc") != NULL);
        CHECK(strstr(mk, "SRC := main.c lib/util.c") != NULL);
        CHECK(strstr(mk, "im Projektordner") != NULL);
        CHECK(AvibeGenIsCSource("a.c") && !AvibeGenIsCSource(".c") &&
              !AvibeGenIsCSource("a.h") && !AvibeGenIsCSource("c"));
        CHECK(AvibeGenIsHeader("a.h") && !AvibeGenIsHeader("a.c"));
        CHECK(AvibeGenSafeMakePath("lib/inc/a_b-1.c"));
        CHECK(!AvibeGenSafeMakePath("my file.c") && !AvibeGenSafeMakePath("a$b.c") &&
              !AvibeGenSafeMakePath("") && !AvibeGenSafeMakePath("a:b.c"));
    }

    return failures != 0;
}
