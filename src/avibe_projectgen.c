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
    "AmigaOS-Bibliothek (.library)",
    NULL
};

static const char *const TemplateKeys[AVIBE_TEMPLATE_COUNT] =
{
    "leer", "shell", "mui", "lib", "amilib"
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

    if (strcmp(info->type, "lib") == 0 || strcmp(info->type, "amilib") == 0)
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

BOOL AvibeGenIsCSource(const char *name)
{
    ULONG n = name != NULL ? (ULONG)strlen(name) : 0;

    return n > 2 && name[n - 2] == '.' && name[n - 1] == 'c';
}

BOOL AvibeGenIsHeader(const char *name)
{
    ULONG n = name != NULL ? (ULONG)strlen(name) : 0;

    return n > 2 && name[n - 2] == '.' && (name[n - 1] == 'h' || name[n - 1] == 'H');
}

BOOL AvibeGenSafeMakePath(const char *path)
{
    if (path == NULL || path[0] == '\0')
        return FALSE;
    for (; *path != '\0'; path++)
    {
        unsigned char ch = (unsigned char)*path;

        if (ch <= ' ' || ch == 127 || strchr("$#:;=%\\\"'()*?|<>&~`!", ch) != NULL)
            return FALSE;
    }
    return TRUE;
}

ULONG AvibeGenMakefile(const struct AvibeProjectInfo *info,
                       const struct AvibeToolchain *toolchain,
                       const char *const *sources, ULONG count, char *out,
                       ULONG size)
{
    return AvibeGenMakefileEx(info, toolchain, sources, count, NULL, 0, out,
                              size);
}

ULONG AvibeGenMakefileEx(const struct AvibeProjectInfo *info,
                         const struct AvibeToolchain *toolchain,
                         const char *const *sources, ULONG count,
                         const char *const *incDirs, ULONG incCount,
                         char *out, ULONG size)
{
    struct AvibeToolchain tc;
    char incFlag[AVIBE_TC_DIRLEN + 8], libFlag[AVIBE_TC_DIRLEN + 8];
    char target[AVIBE_PROJECT_TARGETLEN];
    BOOL isLib = strcmp(info->type, "lib") == 0;
    BOOL isAmiLib = strcmp(info->type, "amilib") == 0;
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
    if (strcmp(info->type, AVIBE_TYPE_IMPORT) == 0)
        ADD("# Der Assistent schreibt diese Datei aus allen *.c im Projektordner neu.\n");
    else
        ADD("# Der Assistent schreibt diese Datei aus den Quelldateien in src/ neu.\n");
    ADD("# Eigene Einstellungen und Regeln gehoeren in %s,\n",
        AVIBE_GEN_MAKEFILE_USER);
    ADD("# Compiler- und Linkeroptionen auch in Avibe.project (cflags, ldflags).\n");
    ADD("# Wer dieses Makefile selbst pflegen will, loescht die erste Zeile.\n\n");

    ADD("CC := %s\n", tc.compiler);
    ADD("RM := Delete\n");
    ADD("RMFLAGS := QUIET FORCE\n");
    ADD("TARGET := %s%s%s\n", isLib ? "lib" : "", target,
        isLib ? ".a" : (isAmiLib ? ".library" : ""));
    /* Eine .library hat kein libc: ohne -fno-tree-loop-distribute-patterns
       macht der Compiler aus Schleifen memcpy/memset-Aufrufe. */
    ADD("CFLAGS := %s -Iinc -MMD -MP%s", tc.stdFlags, incFlag);
    for (i = 0; i < incCount; i++)
        ADD(" -I%s", incDirs[i]);
    ADD("%s%s%s\n", isAmiLib ? " -fno-tree-loop-distribute-patterns" : "",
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
        else if (isAmiLib)
            ADD("$(TARGET): $(OBJ)\n\t$(CC) -nostartfiles -o $@ $(OBJ) $(LDFLAGS)\n\n");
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
        case AVIBE_TEMPLATE_AMILIB:
            return 5;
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


/*
 * Platzhalter in AmigaOS-Bibliotheksvorlagen ersetzen: @NAME@ (Projektname),
 * @T@ (Zielname), @C@ (Zielname mit grossem Anfangsbuchstaben), @U@ (Zielname
 * gross). Rueckgabe: Laenge, 0 wenn der Puffer zu klein ist.
 */
static ULONG Expand(char *out, ULONG size, const char *tpl, const char *name,
                    const char *target)
{
    char upper[AVIBE_PROJECT_TARGETLEN], cap[AVIBE_PROJECT_TARGETLEN];
    ULONG used = 0;

    UpperName(upper, sizeof(upper), target);
    snprintf(cap, sizeof(cap), "%s", target);
    if (cap[0] >= 'a' && cap[0] <= 'z')
        cap[0] = (char)(cap[0] - 32);

    while (*tpl != '\0')
    {
        const char *value = NULL;
        ULONG skip = 0, length;

        if (*tpl == '@')
        {
            if (strncmp(tpl, "@NAME@", 6) == 0)
                value = name, skip = 6;
            else if (strncmp(tpl, "@T@", 3) == 0)
                value = target, skip = 3;
            else if (strncmp(tpl, "@C@", 3) == 0)
                value = cap, skip = 3;
            else if (strncmp(tpl, "@U@", 3) == 0)
                value = upper, skip = 3;
        }
        if (value != NULL)
        {
            length = (ULONG)strlen(value);
            if (used + length + 1 > size)
                return 0;
            memcpy(out + used, value, length);
            used += length;
            tpl += skip;
        }
        else
        {
            if (used + 2 > size)
                return 0;
            out[used++] = *tpl++;
        }
    }
    out[used] = '\0';
    return used;
}

/* ---- AmigaOS-Bibliothek (.library), Muster wie avibe.library ---------- */

static const char AmiLibInit[] =
    "/*\n"
    " * @NAME@ - AmigaOS-4-Bibliothek (@T@.library)\n"
    " *\n"
    " * Bauen: Projekt > Bauen. Installieren: @T@.library nach LIBS: kopieren und\n"
    " * \"Avail FLUSH\" ausfuehren. Eigene Funktionen:\n"
    " *   inc/@T@_lib.h      Schnittstelle (Funktionen der Bibliothek)\n"
    " *   inc/@T@_vectors.h  Vektortabelle (gleiche Reihenfolge wie die Schnittstelle)\n"
    " *   src/@T@_main.c     der Code der Funktionen\n"
    " * Die Datei folgt dem Muster der Bibliotheken aus dem SDK (idltool).\n"
    " */\n"
    "\n"
    "#include <exec/exec.h>\n"
    "#include <exec/exectags.h>\n"
    "#include <exec/interfaces.h>\n"
    "#include <proto/exec.h>\n"
    "#include <dos/dos.h>\n"
    "\n"
    "#include \"@T@_rev.h\"\n"
    "#include \"@T@_lib.h\"\n"
    "\n"
    "STATIC CONST UBYTE\n"
    "#ifdef __GNUC__\n"
    "__attribute__((used))\n"
    "#endif\n"
    "verstag[] = VERSTAG;\n"
    "\n"
    "struct @C@LibBase\n"
    "{\n"
    "    struct Library libNode;\n"
    "    BPTR segList;\n"
    "    /* weitere Felder der Bibliothek hier */\n"
    "};\n"
    "\n"
    "/*\n"
    " * Das System erwartet ein Symbol _start. Die Bibliothek ist nicht\n"
    " * ausfuehrbar; wer sie startet, bekommt einen Fehlercode.\n"
    " */\n"
    "int32 _start(void);\n"
    "\n"
    "int32 _start(void)\n"
    "{\n"
    "    return 100;\n"
    "}\n"
    "\n"
    "/* Bibliothek oeffnen */\n"
    "STATIC struct Library *libOpen(struct LibraryManagerInterface *Self, ULONG version)\n"
    "{\n"
    "    struct @C@LibBase *libBase = (struct @C@LibBase *)Self->Data.LibBase;\n"
    "\n"
    "    if (version > VERSION)\n"
    "        return NULL;\n"
    "\n"
    "    /* Eigener Code beim Oeffnen: hier; bei Fehler vor dem Zaehlen NULL geben. */\n"
    "\n"
    "    libBase->libNode.lib_OpenCnt++;\n"
    "    return (struct Library *)libBase;\n"
    "}\n"
    "\n"
    "/* Bibliothek schliessen */\n"
    "STATIC APTR libClose(struct LibraryManagerInterface *Self)\n"
    "{\n"
    "    struct @C@LibBase *libBase = (struct @C@LibBase *)Self->Data.LibBase;\n"
    "\n"
    "    /* Rueckgaengig machen, was libOpen getan hat. */\n"
    "    libBase->libNode.lib_OpenCnt--;\n"
    "    return 0;\n"
    "}\n"
    "\n"
    "/* Bibliothek entfernen */\n"
    "STATIC APTR libExpunge(struct LibraryManagerInterface *Self)\n"
    "{\n"
    "    struct ExecIFace *IExec\n"
    "        = (struct ExecIFace *)(*(struct ExecBase **)4)->MainInterface;\n"
    "    APTR result = (APTR)0;\n"
    "    struct @C@LibBase *libBase = (struct @C@LibBase *)Self->Data.LibBase;\n"
    "\n"
    "    if (libBase->libNode.lib_OpenCnt == 0)\n"
    "    {\n"
    "        result = (APTR)libBase->segList;\n"
    "        /* Rueckgaengig machen, was libInit getan hat. */\n"
    "        IExec->Remove((struct Node *)libBase);\n"
    "        IExec->DeleteLibrary(&libBase->libNode);\n"
    "    }\n"
    "    else\n"
    "    {\n"
    "        result = (APTR)0;\n"
    "        libBase->libNode.lib_Flags |= LIBF_DELEXP;\n"
    "    }\n"
    "    return result;\n"
    "}\n"
    "\n"
    "/* Init-Funktion des ROMTag */\n"
    "STATIC struct Library *libInit(struct Library *LibraryBase, APTR seglist, struct Interface *exec)\n"
    "{\n"
    "    struct @C@LibBase *libBase = (struct @C@LibBase *)LibraryBase;\n"
    "    struct ExecIFace *IExec\n"
    "#ifdef __GNUC__\n"
    "        __attribute__((unused))\n"
    "#endif\n"
    "        = (struct ExecIFace *)exec;\n"
    "\n"
    "    libBase->libNode.lib_Node.ln_Type = NT_LIBRARY;\n"
    "    libBase->libNode.lib_Node.ln_Pri  = 0;\n"
    "    libBase->libNode.lib_Node.ln_Name = \"@T@.library\";\n"
    "    libBase->libNode.lib_Flags        = LIBF_SUMUSED|LIBF_CHANGED;\n"
    "    libBase->libNode.lib_Version      = VERSION;\n"
    "    libBase->libNode.lib_Revision     = REVISION;\n"
    "    libBase->libNode.lib_IdString     = VSTRING;\n"
    "\n"
    "    libBase->segList = (BPTR)seglist;\n"
    "\n"
    "    /* Weitere Bibliotheken oeffnen: hier, mit IExec->OpenLibrary(...). */\n"
    "\n"
    "    return (struct Library *)libBase;\n"
    "}\n"
    "\n"
    "/* ------------------- Manager-Schnittstelle ------------------------ */\n"
    "STATIC LONG _manager_Obtain(struct LibraryManagerInterface *Self)\n"
    "{\n"
    "    return Self->Data.RefCount++;\n"
    "}\n"
    "\n"
    "STATIC ULONG _manager_Release(struct LibraryManagerInterface *Self)\n"
    "{\n"
    "    return Self->Data.RefCount--;\n"
    "}\n"
    "\n"
    "STATIC CONST APTR lib_manager_vectors[] =\n"
    "{\n"
    "    _manager_Obtain,\n"
    "    _manager_Release,\n"
    "    NULL,\n"
    "    NULL,\n"
    "    libOpen,\n"
    "    libClose,\n"
    "    libExpunge,\n"
    "    NULL,\n"
    "    (APTR)-1\n"
    "};\n"
    "\n"
    "STATIC CONST struct TagItem lib_managerTags[] =\n"
    "{\n"
    "    { MIT_Name,        (Tag)\"__library\"       },\n"
    "    { MIT_VectorTable, (Tag)lib_manager_vectors },\n"
    "    { MIT_Version,     1                        },\n"
    "    { TAG_DONE,        0                        }\n"
    "};\n"
    "\n"
    "/* ------------------- Schnittstelle \"main\" ------------------------ */\n"
    "\n"
    "#include \"@T@_vectors.h\"\n"
    "\n"
    "STATIC CONST struct TagItem mainTags[] =\n"
    "{\n"
    "    { MIT_Name,        (Tag)\"main\" },\n"
    "    { MIT_VectorTable, (Tag)main_vectors },\n"
    "    { MIT_Version,     1 },\n"
    "    { TAG_DONE,        0 }\n"
    "};\n"
    "\n"
    "STATIC CONST CONST_APTR libInterfaces[] =\n"
    "{\n"
    "    lib_managerTags,\n"
    "    mainTags,\n"
    "    NULL\n"
    "};\n"
    "\n"
    "STATIC CONST struct TagItem libCreateTags[] =\n"
    "{\n"
    "    { CLT_DataSize,    sizeof(struct @C@LibBase) },\n"
    "    { CLT_InitFunc,    (Tag)libInit },\n"
    "    { CLT_Interfaces,  (Tag)libInterfaces },\n"
    "    { TAG_DONE,        0 }\n"
    "};\n"
    "\n"
    "/* ------------------- ROMTag ------------------------ */\n"
    "STATIC CONST struct Resident lib_res\n"
    "#ifdef __GNUC__\n"
    "__attribute__((used))\n"
    "#endif\n"
    "=\n"
    "{\n"
    "    RTC_MATCHWORD,\n"
    "    (struct Resident *)&lib_res,\n"
    "    (APTR)(&lib_res + 1),\n"
    "    RTF_NATIVE|RTF_AUTOINIT,    /* RTF_COLDSTART, wenn sie resident sein soll */\n"
    "    VERSION,\n"
    "    NT_LIBRARY,\n"
    "    0,\n"
    "    \"@T@.library\",\n"
    "    VSTRING,\n"
    "    (APTR)libCreateTags\n"
    "};\n";

static const char AmiLibMain[] =
    "/*\n"
    " * @NAME@ - Funktionen der Schnittstelle \"main\" (@T@.library)\n"
    " *\n"
    " * Neue Funktion: hier schreiben, in inc/@T@_lib.h in struct @C@IFace und in\n"
    " * inc/@T@_vectors.h in main_vectors an gleicher Stelle eintragen (immer vor\n"
    " * dem letzten Eintrag, gleiche Reihenfolge).\n"
    " */\n"
    "\n"
    "#include <exec/types.h>\n"
    "#include <exec/interfaces.h>\n"
    "\n"
    "#include \"@T@_rev.h\"\n"
    "#include \"@T@_lib.h\"\n"
    "\n"
    "/* Referenzzaehler der Schnittstelle */\n"
    "ULONG _@T@_Obtain(struct @C@IFace *Self)\n"
    "{\n"
    "    return Self->Data.RefCount++;\n"
    "}\n"
    "\n"
    "ULONG _@T@_Release(struct @C@IFace *Self)\n"
    "{\n"
    "    return Self->Data.RefCount--;\n"
    "}\n"
    "\n"
    "/* Beispiel: zwei Zahlen addieren */\n"
    "LONG _@T@_Add(struct @C@IFace *Self, LONG a, LONG b)\n"
    "{\n"
    "    (void)Self;\n"
    "    return a + b;\n"
    "}\n"
    "\n"
    "/* Version der Bibliothek */\n"
    "ULONG _@T@_GetVersion(struct @C@IFace *Self)\n"
    "{\n"
    "    (void)Self;\n"
    "    return VERSION;\n"
    "}\n";

static const char AmiLibRev[] =
    "#ifndef @U@_REV_H\n"
    "#define @U@_REV_H\n"
    "\n"
    "/* Von Hand gepflegt: bei jeder Aenderung Revision (und Text) anpassen. */\n"
    "#define VERSION 1\n"
    "#define REVISION 0\n"
    "#define VSTRING \"@T@.library 1.0\"\n"
    "#define VERSTAG \"\\0$VER: @T@.library 1.0\"\n"
    "\n"
    "#endif /* @U@_REV_H */\n";

static const char AmiLibHeader[] =
    "#ifndef @U@_LIB_H\n"
    "#define @U@_LIB_H\n"
    "\n"
    "/*\n"
    " * Schnittstelle \"main\" von @T@.library (@NAME@).\n"
    " *\n"
    " * Benutzung in einem Programm (ohne #define __USE_INLINE__; der Compiler\n"
    " * uebergibt den Interface-Zeiger \"Self\" beim Aufruf selbst, er steht\n"
    " * NICHT in der Argumentliste des Aufrufs):\n"
    " *\n"
    " *   struct Library *base = IExec->OpenLibrary(\"@T@.library\", 1);\n"
    " *   struct @C@IFace *I@C@ =\n"
    " *       (struct @C@IFace *)IExec->GetInterface(base, \"main\", 1, NULL);\n"
    " *   LONG sum = I@C@->Add(2, 3);\n"
    " *   ULONG version = I@C@->GetVersion();\n"
    " *   IExec->DropInterface((struct Interface *)I@C@);\n"
    " *   IExec->CloseLibrary(base);\n"
    " *\n"
    " * Neue Funktionen immer VOR dem Ende anhaengen, damit alte Programme\n"
    " * weiterlaufen (und in inc/@T@_vectors.h gleich eintragen).\n"
    " */\n"
    "\n"
    "#ifndef EXEC_TYPES_H\n"
    "#include <exec/types.h>\n"
    "#endif\n"
    "#ifndef EXEC_EXEC_H\n"
    "#include <exec/exec.h>\n"
    "#endif\n"
    "#ifndef EXEC_INTERFACES_H\n"
    "#include <exec/interfaces.h>\n"
    "#endif\n"
    "\n"
    "struct @C@IFace\n"
    "{\n"
    "    struct InterfaceData Data;\n"
    "\n"
    "    ULONG APICALL (*Obtain)(struct @C@IFace *Self);\n"
    "    ULONG APICALL (*Release)(struct @C@IFace *Self);\n"
    "    void APICALL (*Expunge)(struct @C@IFace *Self);\n"
    "    struct Interface * APICALL (*Clone)(struct @C@IFace *Self);\n"
    "    LONG APICALL (*Add)(struct @C@IFace *Self, LONG a, LONG b);\n"
    "    ULONG APICALL (*GetVersion)(struct @C@IFace *Self);\n"
    "};\n"
    "\n"
    "#endif /* @U@_LIB_H */\n";

static const char AmiLibVectors[] =
    "/* Vektortabelle der Schnittstelle \"main\" (nur von init.c eingebunden). */\n"
    "\n"
    "extern ULONG VARARGS68K _@T@_Obtain(struct @C@IFace *);\n"
    "extern ULONG VARARGS68K _@T@_Release(struct @C@IFace *);\n"
    "extern LONG  VARARGS68K _@T@_Add(struct @C@IFace *, LONG a, LONG b);\n"
    "extern ULONG VARARGS68K _@T@_GetVersion(struct @C@IFace *);\n"
    "\n"
    "STATIC CONST APTR main_vectors[] =\n"
    "{\n"
    "    _@T@_Obtain,\n"
    "    _@T@_Release,\n"
    "    NULL,\n"
    "    NULL,\n"
    "    _@T@_Add,\n"
    "    _@T@_GetVersion,\n"
    "    (APTR)-1\n"
    "};\n";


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
        case AVIBE_TEMPLATE_AMILIB:
        {
            static const char *const dirs[5] = { "src/init.c", "src/%s_main.c",
                                                 "inc/%s_rev.h", "inc/%s_lib.h",
                                                 "inc/%s_vectors.h" };
            const char *const texts[5] = { AmiLibInit, AmiLibMain, AmiLibRev,
                                           AmiLibHeader, AmiLibVectors };

            n = snprintf(path, pathSize, dirs[index], target);
            if (n < 0 || (ULONG)n >= pathSize)
                return 0;
            return Expand(out, size, texts[index], shown, target);
        }
        default:
            return 0;
    }
    if (n < 0 || (ULONG)n >= size)
        return 0;
    return (ULONG)n;
}
