/*
 * Test der Compiler-Konfiguration und SDK-Erkennung.
 *   gcc -Wall -Iinc -Itests/stub -o /tmp/tc tests/toolchain_test.c \
 *       src/avibe_toolchain.c  src/avibe_msg.c tests/stub/locale_stub.c && /tmp/tc
 */
#include <stdio.h>
#include <string.h>
#include "avibe_toolchain.h"

static int failures;
#define CHECK(cond) do { if (!(cond)) { failures++; printf("FEHLER Zeile %d: %s\n", __LINE__, #cond); } } while (0)

/* Nachgebildetes SDK: Liste der vorhandenen Pfade. */
static const char *const Present[] = {
    "SDK:", "SDK:Include/include_h", "SDK:local/newlib/lib", "SDK:gcc/bin/gcc",
    NULL
};

static BOOL Exists(const char *path, void *context)
{
    const char *const *list = (const char *const *)context;
    int i;

    for (i = 0; list[i] != NULL; i++)
        if (strcmp(list[i], path) == 0)
            return TRUE;
    return FALSE;
}

int main(void)
{
    struct AvibeToolchain global, out;
    struct AvibeProjectInfo info;
    struct AvibeSdkInfo sdk;
    char report[1100];

    AvibeToolchainDefaults(&out);
    CHECK(strcmp(out.compiler, "gcc") == 0);
    CHECK(strcmp(out.stdFlags, "-Wall -Wextra -O2") == 0);
    CHECK(out.incDir[0] == '\0' && out.libDir[0] == '\0');

    memset(&info, 0, sizeof info);
    AvibeToolchainResolve(NULL, &info, &out);
    CHECK(strcmp(out.compiler, "gcc") == 0);

    memset(&global, 0, sizeof global);
    strcpy(global.incDir, "SDK:inc");
    AvibeToolchainResolve(&global, &info, &out);       /* leere Felder -> Standard */
    CHECK(strcmp(out.compiler, "gcc") == 0);
    CHECK(strcmp(out.stdFlags, "-Wall -Wextra -O2") == 0);
    CHECK(strcmp(out.incDir, "SDK:inc") == 0);

    strcpy(global.compiler, "ppc-amigaos-gcc");
    strcpy(global.stdFlags, "-O1");
    AvibeToolchainResolve(&global, &info, &out);
    CHECK(strcmp(out.compiler, "ppc-amigaos-gcc") == 0);
    CHECK(strcmp(out.stdFlags, "-O1") == 0);

    strcpy(info.compiler, "clang");
    AvibeToolchainResolve(&global, &info, &out);       /* Projekt gewinnt */
    CHECK(strcmp(out.compiler, "clang") == 0);
    CHECK(strcmp(out.stdFlags, "-O1") == 0);
    strcpy(info.stdflags, "-Os");
    AvibeToolchainResolve(&global, &info, &out);
    CHECK(strcmp(out.stdFlags, "-Os") == 0);

    AvibeToolchainDetect("SDK:", Exists, (void *)Present, &sdk);
    CHECK(sdk.found);
    CHECK(strcmp(sdk.compiler, "SDK:gcc/bin/gcc") == 0);
    CHECK(strcmp(sdk.incDir, "SDK:Include/include_h") == 0);
    CHECK(strcmp(sdk.libDir, "SDK:local/newlib/lib") == 0);
    AvibeToolchainReport(&sdk, report, sizeof report);
    CHECK(strstr(report, "SDK: found") != NULL);
    CHECK(strstr(report, "Include: SDK:Include/include_h") != NULL);

    AvibeToolchainDetect("Work:Dev/SDK", Exists, (void *)Present, &sdk);
    CHECK(!sdk.found);                                 /* Wurzel fehlt */
    AvibeToolchainReport(&sdk, report, sizeof report);
    CHECK(strstr(report, "not found") != NULL);

    {
        static const char *const OnlyRoot[] = { "SDK:", NULL };

        AvibeToolchainDetect("SDK:", Exists, (void *)OnlyRoot, &sdk);
        CHECK(sdk.found && sdk.compiler[0] == '\0' && sdk.incDir[0] == '\0');
        AvibeToolchainReport(&sdk, report, sizeof report);
        CHECK(strstr(report, "(not found)") != NULL);
    }
    AvibeToolchainDetect("", Exists, (void *)Present, &sdk);
    CHECK(!sdk.found);

    if (failures == 0)
        printf("Alle Pruefungen bestanden.\n");
    return failures != 0;
}
