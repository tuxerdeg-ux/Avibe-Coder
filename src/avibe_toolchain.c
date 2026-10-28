#include <stdio.h>
#include <string.h>

#include "avibe_toolchain.h"

/* Suchlisten relativ zum SDK-Ordner (erster Treffer gewinnt). */
static const char *const IncludeCandidates[] = {
    "Include/include_h", "local/newlib/include", "include", NULL
};
static const char *const LibCandidates[] = {
    "local/newlib/lib", "newlib/lib", "lib", NULL
};
static const char *const CompilerCandidates[] = {
    "gcc/bin/gcc", "C/gcc", "bin/gcc", NULL
};

static void CopyText(char *dest, ULONG size, const char *source)
{
    ULONG length = (ULONG)strlen(source);

    if (size == 0)
        return;
    if (length >= size)
        length = size - 1;
    memcpy(dest, source, length);
    dest[length] = '\0';
}

void AvibeToolchainDefaults(struct AvibeToolchain *tc)
{
    memset(tc, 0, sizeof(*tc));
    CopyText(tc->compiler, sizeof(tc->compiler), AVIBE_TC_DEFAULT_COMPILER);
    CopyText(tc->stdFlags, sizeof(tc->stdFlags), AVIBE_TC_DEFAULT_FLAGS);
}

void AvibeToolchainResolve(const struct AvibeToolchain *global,
                           const struct AvibeProjectInfo *info,
                           struct AvibeToolchain *out)
{
    AvibeToolchainDefaults(out);
    if (global != NULL)
    {
        if (global->compiler[0] != '\0')
            CopyText(out->compiler, sizeof(out->compiler), global->compiler);
        if (global->stdFlags[0] != '\0')
            CopyText(out->stdFlags, sizeof(out->stdFlags), global->stdFlags);
        CopyText(out->incDir, sizeof(out->incDir), global->incDir);
        CopyText(out->libDir, sizeof(out->libDir), global->libDir);
    }
    if (info != NULL)
    {
        if (info->compiler[0] != '\0')
            CopyText(out->compiler, sizeof(out->compiler), info->compiler);
        if (info->stdflags[0] != '\0')
            CopyText(out->stdFlags, sizeof(out->stdFlags), info->stdflags);
    }
}

/* root + "/" + name nach AmigaDOS-Regeln (nach ':' und '/' kein weiterer '/'). */
static BOOL Join(char *out, ULONG size, const char *root, const char *name)
{
    ULONG length = (ULONG)strlen(root);
    ULONG nameLength = (ULONG)strlen(name);
    BOOL slash = length > 0 && root[length - 1] != ':' && root[length - 1] != '/';

    if (length + (slash ? 1 : 0) + nameLength + 1 > size)
        return FALSE;
    memcpy(out, root, length);
    if (slash)
        out[length++] = '/';
    memcpy(out + length, name, nameLength + 1);
    return TRUE;
}

static void FindFirst(const char *root, const char *const *candidates,
                      AvibeExistsFunc exists, void *context, char *out,
                      ULONG size)
{
    char path[AVIBE_TC_DIRLEN];
    ULONG i;

    out[0] = '\0';
    for (i = 0; candidates[i] != NULL; i++)
        if (Join(path, sizeof(path), root, candidates[i]) &&
            exists(path, context))
        {
            CopyText(out, size, path);
            return;
        }
}

void AvibeToolchainDetect(const char *root, AvibeExistsFunc exists,
                          void *context, struct AvibeSdkInfo *out)
{
    memset(out, 0, sizeof(*out));
    if (root == NULL || root[0] == '\0' || exists == NULL)
        return;
    CopyText(out->root, sizeof(out->root), root);
    if (!exists(root, context))
        return;
    out->found = TRUE;
    FindFirst(root, CompilerCandidates, exists, context, out->compiler,
              sizeof(out->compiler));
    FindFirst(root, IncludeCandidates, exists, context, out->incDir,
              sizeof(out->incDir));
    FindFirst(root, LibCandidates, exists, context, out->libDir,
              sizeof(out->libDir));
}

void AvibeToolchainReport(const struct AvibeSdkInfo *sdk, char *out,
                          ULONG size)
{
    if (size == 0)
        return;
    if (!sdk->found)
    {
        snprintf(out, size, "%s nicht gefunden.\n"
                 "Pfade bitte von Hand eintragen.", sdk->root);
        return;
    }
    snprintf(out, size, "%s gefunden.\nCompiler: %s\nInclude: %s\nLib: %s",
             sdk->root,
             sdk->compiler[0] != '\0' ? sdk->compiler : "(nicht gefunden)",
             sdk->incDir[0] != '\0' ? sdk->incDir : "(nicht gefunden)",
             sdk->libDir[0] != '\0' ? sdk->libDir : "(nicht gefunden)");
}
