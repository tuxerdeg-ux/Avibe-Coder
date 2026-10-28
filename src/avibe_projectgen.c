/*
 * Dateiinhalte fuer den Projektassistenten (siehe avibe_projectgen.h).
 */

#include <stdio.h>
#include <string.h>

#include "avibe_projectgen.h"

const char *const AvibeTemplateNames[AVIBE_TEMPLATE_COUNT + 1] =
{
    "Leeres Projekt",
    "C-Programm (Shell)",
    "MUI-Anwendung",
    "Bibliothek (statisch)",
    NULL
};

static const char *const TemplateKeys[AVIBE_TEMPLATE_COUNT] =
{
    "leer", "shell", "mui", "lib"
};

const char *AvibeTemplateKey(ULONG type)
{
    return type < AVIBE_TEMPLATE_COUNT ? TemplateKeys[type] : TemplateKeys[0];
}

LONG AvibeTemplateFromKey(const char *key)
{
    ULONG i;

    for (i = 0; key != NULL && i < AVIBE_TEMPLATE_COUNT; i++)
        if (strcmp(key, TemplateKeys[i]) == 0)
            return (LONG)i;
    return -1;
}

void AvibeGenTargetName(char *out, ULONG size, const char *name)
{
    ULONG length = 0;

    if (size == 0)
        return;

    /* Fuehrende Ziffer: Buchstabe voranstellen, damit es ein C-Name bleibt. */
    if (name != NULL && name[0] >= '0' && name[0] <= '9' && length + 1 < size)
        out[length++] = 'p';

    while (name != NULL && *name != '\0' && length + 1 < size)
    {
        unsigned char c = (unsigned char)*name++;

        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '_')
            out[length++] = (char)c;
        else if (c == ' ' || c == '-')
            out[length++] = '_';
    }
    if (length == 0)
    {
        const char *fallback = "projekt";

        while (*fallback != '\0' && length + 1 < size)
            out[length++] = *fallback++;
    }
    out[length] = '\0';
}

/* Text fuer ein C-Stringliteral: Anfuehrungszeichen, Backslash, % und
   Steuerzeichen entfernen. */
static void CText(char *out, ULONG size, const char *text)
{
    ULONG length = 0;

    if (size == 0)
        return;
    while (text != NULL && *text != '\0' && length + 1 < size)
    {
        unsigned char c = (unsigned char)*text++;

        if (c >= 32 && c != 127 && c != '"' && c != '\\' && c != '%')
            out[length++] = (char)c;
    }
    out[length] = '\0';
}

/* ---- Makefile ------------------------------------------------------- */

BOOL AvibeGenProgramPath(const struct AvibeProjectInfo *info, const char *dir,
                         char *out, ULONG size)
{
    char target[AVIBE_PROJECT_TARGETLEN];

    if (strcmp(info->type, "lib") == 0)
        return FALSE;
    AvibeGenTargetName(target, sizeof(target),
                       info->target[0] != '\0' ? info->target : info->name);
    return AvibeProjectJoinPath(out, size, dir, target);
}

BOOL AvibeGenIsGeneratedMakefile(const char *text, ULONG length)
{
    ULONG i, marker = (ULONG)strlen(AVIBE_GEN_MARKER);

    /* Die Kennzeile steht in den ersten Zeilen. */
    if (length > 400)
        length = 400;
    for (i = 0; text != NULL && i + marker <= length; i++)
        if (memcmp(text + i, AVIBE_GEN_MARKER, marker) == 0)
            return TRUE;
    return FALSE;
}

/* Pfad als Compiler-Option "-I<pfad>" bzw. "-L<pfad>"; Leerzeichen -> Anfuehrungszeichen. */
static ULONG PathFlag(char *out, ULONG size, char option, const char *dir)
{
    if (dir[0] == '\0')
    {
        out[0] = '\0';
        return 0;
    }
    return (ULONG)snprintf(out, size, strchr(dir, ' ') != NULL ? " -%c\"%s\""
                                                              : " -%c%s",
                           option, dir);
}

ULONG AvibeGenMakefile(const struct AvibeProjectInfo *info,
                       const struct AvibeToolchain *toolchain,
                       const char *const *sources, ULONG count, char *out,
                       ULONG size)
{
    struct AvibeToolchain tc;
    char incFlag[AVIBE_TC_DIRLEN + 8], libFlag[AVIBE_TC_DIRLEN + 8];
    char target[AVIBE_PROJECT_TARGETLEN];
    BOOL isLib = strcmp(info->type, "lib") == 0;
    BOOL isMui = strcmp(info->type, "mui") == 0;
    ULONG used = 0, i;
    int n;

    AvibeGenTargetName(target, sizeof(target),
                       info->target[0] != '\0' ? info->target : info->name);
    AvibeToolchainResolve(toolchain, info, &tc);   /* inkl. compiler=/stdflags= des Projekts */
    PathFlag(incFlag, sizeof(incFlag), 'I', tc.incDir);
    PathFlag(libFlag, sizeof(libFlag), 'L', tc.libDir);

#define ADD(...) do { \
        n = snprintf(out + used, size - used, __VA_ARGS__); \
        if (n < 0 || (ULONG)n >= size - used) return 0; \
        used += (ULONG)n; } while (0)

    if (size < 2)
        return 0;

    ADD("# %s von Avibe Coder - nicht von Hand aendern!\n", AVIBE_GEN_MARKER);
    ADD("# Der Assistent schreibt diese Datei aus den Quelldateien in src/ neu.\n");
    ADD("# Eigene Einstellungen und Regeln gehoeren in %s,\n",
        AVIBE_GEN_MAKEFILE_USER);
    ADD("# Compiler- und Linkeroptionen auch in Avibe.project (cflags, ldflags).\n");
    ADD("# Wer dieses Makefile selbst pflegen will, loescht die erste Zeile.\n\n");

    ADD("CC := %s\n", tc.compiler);
    ADD("RM := Delete\n");
    ADD("RMFLAGS := QUIET FORCE\n");
    ADD("TARGET := %s%s%s\n", isLib ? "lib" : "", target, isLib ? ".a" : "");
    ADD("CFLAGS := %s -Iinc -MMD -MP%s%s%s\n", tc.stdFlags, incFlag,
        info->cflags[0] != '\0' ? " " : "", info->cflags);
    /* MUI-Programme brauchen -lauto (oeffnet muimaster/intuition selbst). */
    ADD("LDFLAGS :=%s%s%s%s\n", libFlag, isMui ? " -lauto" : "",
        info->ldflags[0] != '\0' ? " " : "", info->ldflags);

    if (count == 0)
        ADD("SRC :=\n");
    else
    {
        ADD("SRC :=");
        for (i = 0; i < count; i++)
            ADD(" %s", sources[i]);
        ADD("\n");
    }
    ADD("OBJ := $(SRC:.c=.o)\n\n");
    ADD("-include %s\n\n", AVIBE_GEN_MAKEFILE_USER);

    ADD(".PHONY: all clean\n\n");
    if (count == 0)
    {
        ADD("all:\n\t@echo \"Keine Quelldateien in src/\"\n\n");
    }
    else
    {
        ADD("all: $(TARGET)\n\n");
        if (isLib)
            ADD("$(TARGET): $(OBJ)\n\tar rcs $@ $(OBJ)\n\n");
        else
            ADD("$(TARGET): $(OBJ)\n\t$(CC) -o $@ $(OBJ) $(LDFLAGS)\n\n");
        ADD("%%.o: %%.c\n\t$(CC) $(CFLAGS) -c -o $@ $<\n\n");
    }
    ADD("clean:\n\t-$(RM) $(OBJ) $(OBJ:.o=.d) $(TARGET) $(RMFLAGS)\n\n");
    ADD("-include $(OBJ:.o=.d)\n");
#undef ADD
    return used;
}

/* ---- Vorlagendateien ------------------------------------------------ */

ULONG AvibeGenSourceCount(ULONG type)
{
    switch (type)
    {
        case AVIBE_TEMPLATE_SHELL:
        case AVIBE_TEMPLATE_MUI:
            return 1;
        case AVIBE_TEMPLATE_LIB:
            return 2;
        default:
            return 0;
    }
}

static const char ShellMain[] =
    "/* %s - C-Programm fuer die Shell */\n"
    "\n"
    "#include <stdio.h>\n"
    "\n"
    "int main(int argc, char **argv)\n"
    "{\n"
    "    int i;\n"
    "\n"
    "    printf(\"%s\\n\");\n"
    "    for (i = 1; i < argc; i++)\n"
    "        printf(\"Argument %%d: %%s\\n\", i, argv[i]);\n"
    "    return 0;\n"
    "}\n";

static const char MuiMain[] =
    "/* %s - MUI-Anwendung mit einem Fenster */\n"
    "\n"
    "#define __USE_INLINE__\n"
    "\n"
    "#include <exec/types.h>\n"
    "#include <libraries/mui.h>\n"
    "\n"
    "#include <interfaces/muimaster.h>\n"
    "#include <proto/exec.h>\n"
    "#include <proto/intuition.h>\n"
    "#include <proto/muimaster.h>\n"
    "\n"
    "/* muimaster.library oeffnet -lauto nicht selbst. */\n"
    "struct Library *MUIMasterBase = NULL;\n"
    "struct MUIMasterIFace *IMUIMaster = NULL;\n"
    "\n"
    "int main(void)\n"
    "{\n"
    "    Object *app, *window, *quit;\n"
    "    ULONG signals = 0;\n"
    "\n"
    "    MUIMasterBase = OpenLibrary(\"muimaster.library\", 19);\n"
    "    if (MUIMasterBase != NULL)\n"
    "        IMUIMaster = (struct MUIMasterIFace *)\n"
    "            GetInterface(MUIMasterBase, \"main\", 1, NULL);\n"
    "    if (IMUIMaster == NULL)\n"
    "    {\n"
    "        if (MUIMasterBase != NULL)\n"
    "            CloseLibrary(MUIMasterBase);\n"
    "        return 20;\n"
    "    }\n"
    "\n"
    "    app = ApplicationObject,\n"
    "        MUIA_Application_Title, \"%s\",\n"
    "        MUIA_Application_Base, \"%s\",\n"
    "        SubWindow, window = WindowObject,\n"
    "            MUIA_Window_Title, \"%s\",\n"
    "            MUIA_Window_ID, 0x4D41494E,   /* 'MAIN' */\n"
    "            WindowContents, VGroup,\n"
    "                Child, TextObject,\n"
    "                    TextFrame,\n"
    "                    MUIA_Text_Contents, \"Hallo von %s\",\n"
    "                End,\n"
    "                Child, quit = SimpleButton(\"Beenden\"),\n"
    "            End,\n"
    "        End,\n"
    "    End;\n"
    "\n"
    "    if (app == NULL)\n"
    "    {\n"
    "        DropInterface((struct Interface *)IMUIMaster);\n"
    "        CloseLibrary(MUIMasterBase);\n"
    "        return 20;\n"
    "    }\n"
    "\n"
    "    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, app, 2,\n"
    "             MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);\n"
    "    DoMethod(quit, MUIM_Notify, MUIA_Pressed, FALSE, app, 2,\n"
    "             MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);\n"
    "\n"
    "    set(window, MUIA_Window_Open, TRUE);\n"
    "\n"
    "    while ((ULONG)DoMethod(app, MUIM_Application_NewInput, &signals) !=\n"
    "           (ULONG)MUIV_Application_ReturnID_Quit)\n"
    "    {\n"
    "        if (signals != 0)\n"
    "        {\n"
    "            signals = Wait(signals | SIGBREAKF_CTRL_C);\n"
    "            if (signals & SIGBREAKF_CTRL_C)\n"
    "                break;\n"
    "        }\n"
    "    }\n"
    "\n"
    "    MUI_DisposeObject(app);\n"
    "    DropInterface((struct Interface *)IMUIMaster);\n"
    "    CloseLibrary(MUIMasterBase);\n"
    "    return 0;\n"
    "}\n";

static const char LibSource[] =
    "/* %s - statische Bibliothek */\n"
    "\n"
    "#include \"%s.h\"\n"
    "\n"
    "int %s_add(int a, int b)\n"
    "{\n"
    "    return a + b;\n"
    "}\n";

static const char LibHeader[] =
    "#ifndef %s_H\n"
    "#define %s_H\n"
    "\n"
    "/* %s - statische Bibliothek */\n"
    "\n"
    "int %s_add(int a, int b);\n"
    "\n"
    "#endif /* %s_H */\n";

static void UpperName(char *out, ULONG size, const char *text)
{
    ULONG i;

    for (i = 0; text[i] != '\0' && i + 1 < size; i++)
        out[i] = (text[i] >= 'a' && text[i] <= 'z') ? (char)(text[i] - 32)
                                                    : text[i];
    out[i] = '\0';
}

ULONG AvibeGenSource(ULONG type, ULONG index, const char *name,
                     const char *target, char *path, ULONG pathSize,
                     char *out, ULONG size)
{
    char shown[AVIBE_PROJECT_NAMELEN];
    int n = -1;

    if (index >= AvibeGenSourceCount(type) || size < 2)
        return 0;
    CText(shown, sizeof(shown), name);

    switch (type)
    {
        case AVIBE_TEMPLATE_SHELL:
            n = snprintf(path, pathSize, "src/main.c");
            if (n < 0 || (ULONG)n >= pathSize)
                return 0;
            n = snprintf(out, size, ShellMain, shown, shown);
            break;
        case AVIBE_TEMPLATE_MUI:
            n = snprintf(path, pathSize, "src/main.c");
            if (n < 0 || (ULONG)n >= pathSize)
                return 0;
            n = snprintf(out, size, MuiMain, shown, shown, target, shown,
                         shown);
            break;
        case AVIBE_TEMPLATE_LIB:
        {
            char upper[AVIBE_PROJECT_TARGETLEN];

            UpperName(upper, sizeof(upper), target);
            if (index == 0)
            {
                n = snprintf(path, pathSize, "src/%s.c", target);
                if (n < 0 || (ULONG)n >= pathSize)
                    return 0;
                n = snprintf(out, size, LibSource, shown, target, target);
            }
            else
            {
                n = snprintf(path, pathSize, "inc/%s.h", target);
                if (n < 0 || (ULONG)n >= pathSize)
                    return 0;
                n = snprintf(out, size, LibHeader, upper, upper, shown,
                             target, upper);
            }
            break;
        }
        default:
            return 0;
    }
    if (n < 0 || (ULONG)n >= size)
        return 0;
    return (ULONG)n;
}
