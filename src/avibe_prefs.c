#define __USE_INLINE__

#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>
#include <libraries/asl.h>

#include <proto/exec.h>
#include <dos/dos.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "avibe_log.h"
#include "avibe_projectfile.h"
#include "avibe_prefs.h"
#include "avibe_ui_state.h"
#include "avibe_locale.h"
#include "avibe_msg.h"

/* Einstellungen, die neue Editoren bzw. die Shell-Ausgabe erhalten. */
static struct AvibeEditorSettings AvibeCurrentEditorSettings;
static struct AvibeEditorSettings AvibeCurrentShellSettings;

/* Angewendete Werte der Seite "Allgemein". */
static struct AvibeGeneralPrefs AvibeGeneral;

/* Name und Make-Befehl des geoeffneten Projekts (fuer die Seite "Development"). */
static char AvibeProjectName[AVIBE_PROJECT_NAMELEN];
static char AvibeProjectMake[AVIBE_PROJECT_MAKELEN];
static char AvibeProjectCompiler[AVIBE_PROJECT_TARGETLEN];
static char AvibeProjectStdFlags[AVIBE_PROJECT_FLAGSLEN];

/* Die Texte stehen erst nach dem Laden des Katalogs fest: Felder werden
   zur Laufzeit gefuellt (AvibePrefsInitTexts). */
static STRPTR AvibePrefsBottomPages[5];
static STRPTR AvibePrefsEolNames[3];
static STRPTR AvibePrefsDirModes[3];
static STRPTR AvibePrefsPageNames[6];

static void AvibePrefsInitTexts(void)
{
    AvibePrefsBottomPages[0] = (STRPTR)MSG(MSG_INFO);
    AvibePrefsBottomPages[1] = (STRPTR)MSG(MSG_OUTPUT);
    AvibePrefsBottomPages[2] = (STRPTR)MSG(MSG_DEBUGGING_INFO);
    AvibePrefsBottomPages[3] = (STRPTR)MSG(MSG_TERMINAL_SHELL);
    AvibePrefsBottomPages[4] = NULL;

    AvibePrefsEolNames[0] = (STRPTR)MSG(MSG_LF_AMIGA_UNIX);
    AvibePrefsEolNames[1] = (STRPTR)MSG(MSG_CRLF_WINDOWS);
    AvibePrefsEolNames[2] = NULL;

    AvibePrefsDirModes[0] = (STRPTR)MSG(MSG_LAST_USED_FOLDER);
    AvibePrefsDirModes[1] = (STRPTR)MSG(MSG_FIXED_FOLDER);
    AvibePrefsDirModes[2] = NULL;

    AvibePrefsPageNames[0] = (STRPTR)MSG(MSG_GENERAL);
    AvibePrefsPageNames[1] = (STRPTR)MSG(MSG_EDITOR);
    AvibePrefsPageNames[2] = (STRPTR)MSG(MSG_SHELL);
    AvibePrefsPageNames[3] = (STRPTR)MSG(MSG_SYNTAX);
    AvibePrefsPageNames[4] = (STRPTR)MSG(MSG_DEVELOPMENT);
    AvibePrefsPageNames[5] = NULL;
}

#define AVIBE_PREFS_PAGE_GENERAL 0
#define AVIBE_PREFS_PAGE_EDITOR 1
#define AVIBE_PREFS_PAGE_SHELL  2
#define AVIBE_PREFS_PAGE_SYNTAX 3
#define AVIBE_PREFS_PAGE_DEVELOPMENT 4

/*
 * Tokenarten der Seite "Syntax" (Eintrag i gehoert zur Tokenart i+1, also
 * AVIBE_TOK_KEYWORD..AVIBE_TOK_CONSTANT): Anzeigename, Schluessel in der
 * Datei, Standardfarbe (mittlere Helligkeit: lesbar auf hellem und dunklem
 * Hintergrund).
 */
static const char *AvibeSyntaxLabels[AVIBE_SYN_COLORS];

static void AvibePrefsInitSyntaxLabels(void)
{
    AvibeSyntaxLabels[0] = MSG(MSG_KEYWORD);
    AvibeSyntaxLabels[1] = MSG(MSG_TYPE_REGISTER);
    AvibeSyntaxLabels[2] = MSG(MSG_NUMBER);
    AvibeSyntaxLabels[3] = MSG(MSG_STRING);
    AvibeSyntaxLabels[4] = MSG(MSG_COMMENT);
    AvibeSyntaxLabels[5] = MSG(MSG_PREPROCESSOR);
    AvibeSyntaxLabels[6] = MSG(MSG_FUNCTION_COMMAND);
    AvibeSyntaxLabels[7] = MSG(MSG_VARIABLE);
    AvibeSyntaxLabels[8] = MSG(MSG_LABEL_MAKE_TARGET);
    AvibeSyntaxLabels[9] = MSG(MSG_CONSTANT);
}

static const char *const AvibeSyntaxKeys[AVIBE_SYN_COLORS] =
{
    "syn_keyword", "syn_type", "syn_number", "syn_string", "syn_comment",
    "syn_preproc", "syn_function", "syn_variable", "syn_label", "syn_constant"
};

static const ULONG AvibeSyntaxDefaultRgb[AVIBE_SYN_COLORS] =
{
    0x3366CC, 0x1F9E8F, 0xCC6600, 0x2E8B2E, 0x808080,
    0xAA3399, 0xB8860B, 0xCC3333, 0x9966CC, 0x0099CC
};

/* Farbtabelle fuer den Editor (wird bei jedem Abruf neu gefuellt). */
static ULONG AvibeSyntaxTable[AVIBE_SYN_TYPES];

/* ------------------------------------------------------------------------ */
/* Werte                                                                    */
/* ------------------------------------------------------------------------ */

void AvibePrefsDefaults(struct AvibePrefs *prefs)
{
    memset(prefs, 0, sizeof(*prefs));
    prefs->tabSize = 4;
    prefs->fontName[0] = '\0';
    prefs->fontSize = 8;
    snprintf(prefs->textColor, sizeof(prefs->textColor), "m5");
    snprintf(prefs->backgroundColor, sizeof(prefs->backgroundColor), "m2");
    snprintf(prefs->markedColor, sizeof(prefs->markedColor), "m6");
    prefs->cursorWidth = 6;
    prefs->cursorBlink = 0;
}

/* Stiftangabe "rRRRRRRRR,GGGGGGGG,BBBBBBBB" aus 0xRRGGBB. */
static void AvibePrefsRgbToSpec(char *dest, ULONG size, ULONG rgb)
{
    snprintf(dest, size, "r%08lx,%08lx,%08lx",
             (unsigned long)(((rgb >> 16) & 0xff) * 0x01010101UL),
             (unsigned long)(((rgb >> 8) & 0xff) * 0x01010101UL),
             (unsigned long)((rgb & 0xff) * 0x01010101UL));
}

static void AvibePrefsSyntaxDefaults(struct AvibeGeneralPrefs *general)
{
    ULONG i;

    general->syntaxEnabled = 1;
    for (i = 0; i < AVIBE_SYN_COLORS; i++)
        AvibePrefsRgbToSpec(general->syntaxColors[i],
                            sizeof(general->syntaxColors[i]),
                            AvibeSyntaxDefaultRgb[i]);
}

static void AvibePrefsGeneralDefaults(struct AvibeGeneralPrefs *general)
{
    memset(general, 0, sizeof(*general));
    general->restoreSession = 1;
    general->startFolding = 1;
    snprintf(general->compiler, sizeof(general->compiler), "%s",
             AVIBE_TC_DEFAULT_COMPILER);
    snprintf(general->stdFlags, sizeof(general->stdFlags), "%s",
             AVIBE_TC_DEFAULT_FLAGS);
    AvibePrefsSyntaxDefaults(general);
}

static ULONG AvibePrefsClamp(ULONG value, ULONG low, ULONG high)
{
    if (value < low)
        return low;
    if (value > high)
        return high;
    return value;
}

/* Nur druckbare ASCII-Zeichen und eine feste Obergrenze zulassen. */
static void AvibePrefsCopyText(char *dest, ULONG size, const char *source)
{
    ULONG length = 0;

    while (*source != '\0' && length + 1 < size)
    {
        unsigned char c = (unsigned char)*source++;

        if (c >= 32 && c < 127)
            dest[length++] = (char)c;
    }
    dest[length] = '\0';
}

/* Ein Wert fuer Stifte darf nicht leer sein. */
static void AvibePrefsCopyPen(char *dest, ULONG size, const char *source,
                              const char *fallback)
{
    AvibePrefsCopyText(dest, size, source);
    if (dest[0] == '\0')
        AvibePrefsCopyText(dest, size, fallback);
}

static void AvibePrefsSanitize(struct AvibePrefs *prefs)
{
    struct AvibePrefs defaults;

    AvibePrefsDefaults(&defaults);
    prefs->tabSize = AvibePrefsClamp(prefs->tabSize, 2, 12);
    prefs->fontSize = AvibePrefsClamp(prefs->fontSize, 4, 48);
    prefs->cursorWidth = AvibePrefsClamp(prefs->cursorWidth, 1, 6);
    prefs->cursorBlink = prefs->cursorBlink != 0 ? 1 : 0;
    prefs->fontName[sizeof(prefs->fontName) - 1] = '\0';
    AvibePrefsCopyPen(prefs->textColor, sizeof(prefs->textColor),
                      prefs->textColor, defaults.textColor);
    AvibePrefsCopyPen(prefs->backgroundColor, sizeof(prefs->backgroundColor),
                      prefs->backgroundColor, defaults.backgroundColor);
    AvibePrefsCopyPen(prefs->markedColor, sizeof(prefs->markedColor),
                      prefs->markedColor, defaults.markedColor);
}

/* Eine Zeile "schluessel=wert" auswerten; prefix ist "" oder "shell_". */
static BOOL AvibePrefsParseLine(struct AvibePrefs *prefs, const char *prefix,
                                const char *key, const char *value)
{
    ULONG length = (ULONG)strlen(prefix);

    if (strncmp(key, prefix, length) != 0)
        return FALSE;
    key += length;

    if (strcmp(key, "tabsize") == 0)
        prefs->tabSize = (ULONG)strtoul(value, NULL, 10);
    else if (strcmp(key, "fontname") == 0)
        AvibePrefsCopyText(prefs->fontName, sizeof(prefs->fontName), value);
    else if (strcmp(key, "fontsize") == 0)
        prefs->fontSize = (ULONG)strtoul(value, NULL, 10);
    else if (strcmp(key, "textcolor") == 0)
        AvibePrefsCopyText(prefs->textColor, sizeof(prefs->textColor), value);
    else if (strcmp(key, "backgroundcolor") == 0)
        AvibePrefsCopyText(prefs->backgroundColor,
                           sizeof(prefs->backgroundColor), value);
    else if (strcmp(key, "markedcolor") == 0)
        AvibePrefsCopyText(prefs->markedColor, sizeof(prefs->markedColor),
                           value);
    else if (strcmp(key, "cursorwidth") == 0)
        prefs->cursorWidth = (ULONG)strtoul(value, NULL, 10);
    else if (strcmp(key, "cursorblink") == 0)
        prefs->cursorBlink = (ULONG)strtoul(value, NULL, 10);
    else
        return FALSE;

    return TRUE;
}

static void AvibePrefsSanitizeSyntax(struct AvibeGeneralPrefs *g)
{
    struct AvibeGeneralPrefs defaults;
    ULONG i;

    memset(&defaults, 0, sizeof(defaults));
    AvibePrefsSyntaxDefaults(&defaults);
    g->syntaxEnabled = g->syntaxEnabled != 0;
    for (i = 0; i < AVIBE_SYN_COLORS; i++)
        AvibePrefsCopyPen(g->syntaxColors[i], sizeof(g->syntaxColors[i]),
                          g->syntaxColors[i], defaults.syntaxColors[i]);
}

static void AvibePrefsSanitizeGeneral(struct AvibeGeneralPrefs *g)
{
    g->restoreSession = g->restoreSession != 0;
    g->rememberWindow = g->rememberWindow != 0;
    g->bottomPage = AvibePrefsClamp(g->bottomPage, 0, 3);
    g->startLineNumbers = g->startLineNumbers != 0;
    g->startWhitespace = g->startWhitespace != 0;
    g->startFolding = g->startFolding != 0;
    g->newEol = g->newEol != 0 ? 1 : 0;
    g->backupOnSave = g->backupOnSave != 0;
    g->trimTrailing = g->trimTrailing != 0;
    g->finalNewline = g->finalNewline != 0;
    g->openDirMode = g->openDirMode != 0 ? 1 : 0;
    g->openDir[sizeof(g->openDir) - 1] = '\0';
    g->lastDir[sizeof(g->lastDir) - 1] = '\0';
    g->projectDir[sizeof(g->projectDir) - 1] = '\0';
    g->shellPath[sizeof(g->shellPath) - 1] = '\0';
    g->compiler[sizeof(g->compiler) - 1] = '\0';
    g->stdFlags[sizeof(g->stdFlags) - 1] = '\0';
    g->incDir[sizeof(g->incDir) - 1] = '\0';
    g->libDir[sizeof(g->libDir) - 1] = '\0';
    g->saveAllOnQuit = g->saveAllOnQuit != 0;
    g->autosaveMinutes = AvibePrefsClamp(g->autosaveMinutes, 0, 60);
    if (g->winWidth < 200 || g->winHeight < 150 || g->winWidth > 8000 ||
        g->winHeight > 8000)
        g->winWidth = g->winHeight = 0;
    if (g->winLeft < 0)
        g->winLeft = 0;
    if (g->winTop < 0)
        g->winTop = 0;
    AvibePrefsSanitizeSyntax(g);
}

/* Farbschluessel "syn_<art>" der Seite "Syntax". */
static BOOL AvibePrefsParseSyntaxColor(struct AvibeGeneralPrefs *g,
                                       const char *key, const char *value)
{
    ULONG i;

    for (i = 0; i < AVIBE_SYN_COLORS; i++)
    {
        if (strcmp(key, AvibeSyntaxKeys[i]) == 0)
        {
            AvibePrefsCopyText(g->syntaxColors[i], sizeof(g->syntaxColors[i]),
                               value);
            return TRUE;
        }
    }
    return FALSE;
}

/* Schluessel der Seite "Allgemein"; TRUE, wenn die Zeile dazu gehoerte. */
static BOOL AvibePrefsParseGeneral(struct AvibeGeneralPrefs *g,
                                   const char *key, const char *value)
{
    ULONG number = (ULONG)strtoul(value, NULL, 10);

    if (strcmp(key, "restoresession") == 0)
        g->restoreSession = number;
    else if (strcmp(key, "rememberwindow") == 0)
        g->rememberWindow = number;
    else if (strcmp(key, "bottompage") == 0)
        g->bottomPage = number;
    else if (strcmp(key, "startlinenumbers") == 0)
        g->startLineNumbers = number;
    else if (strcmp(key, "startwhitespace") == 0)
        g->startWhitespace = number;
    else if (strcmp(key, "startfolding") == 0)
        g->startFolding = number;
    else if (strcmp(key, "neweol") == 0)
        g->newEol = number;
    else if (strcmp(key, "backup") == 0)
        g->backupOnSave = number;
    else if (strcmp(key, "trimtrailing") == 0)
        g->trimTrailing = number;
    else if (strcmp(key, "finalnewline") == 0)
        g->finalNewline = number;
    else if (strcmp(key, "opendirmode") == 0)
        g->openDirMode = number;
    else if (strcmp(key, "opendir") == 0)
        AvibePrefsCopyText(g->openDir, sizeof(g->openDir), value);
    else if (strcmp(key, "lastdir") == 0)
        AvibePrefsCopyText(g->lastDir, sizeof(g->lastDir), value);
    else if (strcmp(key, "projectdir") == 0)
        AvibePrefsCopyText(g->projectDir, sizeof(g->projectDir), value);
    else if (strcmp(key, "shellpath") == 0)
        AvibePrefsCopyText(g->shellPath, sizeof(g->shellPath), value);
    else if (strcmp(key, "compiler") == 0)
        AvibePrefsCopyText(g->compiler, sizeof(g->compiler), value);
    else if (strcmp(key, "stdflags") == 0)
        AvibePrefsCopyText(g->stdFlags, sizeof(g->stdFlags), value);
    else if (strcmp(key, "sdkinclude") == 0)
        AvibePrefsCopyText(g->incDir, sizeof(g->incDir), value);
    else if (strcmp(key, "sdklib") == 0)
        AvibePrefsCopyText(g->libDir, sizeof(g->libDir), value);
    else if (strcmp(key, "saveallonquit") == 0)
        g->saveAllOnQuit = number;
    else if (strcmp(key, "autosave") == 0)
        g->autosaveMinutes = number;
    else if (strcmp(key, "winleft") == 0)
        g->winLeft = (LONG)atol(value);
    else if (strcmp(key, "wintop") == 0)
        g->winTop = (LONG)atol(value);
    else if (strcmp(key, "winwidth") == 0)
        g->winWidth = (LONG)atol(value);
    else if (strcmp(key, "winheight") == 0)
        g->winHeight = (LONG)atol(value);
    else if (strcmp(key, "syn_enabled") == 0)
        g->syntaxEnabled = number;
    else if (AvibePrefsParseSyntaxColor(g, key, value))
        return TRUE;
    else
        return FALSE;

    return TRUE;
}

static BOOL AvibePrefsReadFile(struct AvibePrefs *prefs,
                               struct AvibePrefs *shellPrefs,
                               struct AvibeGeneralPrefs *general)
{
    FILE *file;
    char line[160];
    BOOL found = FALSE;

    AvibePrefsDefaults(prefs);
    AvibePrefsDefaults(shellPrefs);
    AvibePrefsGeneralDefaults(general);

    file = fopen(AVIBE_PREFS_FILE, "r");
    if (file == NULL)
        return FALSE;

    while (fgets(line, sizeof(line), file) != NULL)
    {
        char *value = strchr(line, '=');
        char *end;

        if (value == NULL)
            continue;
        *value++ = '\0';

        /* Zeilenende entfernen. */
        end = value + strlen(value);
        while (end > value && (end[-1] == '\n' || end[-1] == '\r'))
            *--end = '\0';

        /* "shell_" zuerst pruefen: der Editor kennt keinen Schluessel mit
           diesem Praefix, die Shell-Schluessel duerfen dort nicht landen. */
        if (AvibePrefsParseGeneral(general, line, value))
            found = TRUE;
        else if (AvibePrefsParseLine(shellPrefs, "shell_", line, value))
            found = TRUE;
        else if (strncmp(line, "shell_", 6) != 0 &&
                 AvibePrefsParseLine(prefs, "", line, value))
            found = TRUE;
    }

    fclose(file);
    AvibePrefsSanitize(prefs);
    AvibePrefsSanitize(shellPrefs);
    AvibePrefsSanitizeGeneral(general);
    return found;
}

BOOL AvibePrefsLoad(struct AvibePrefs *prefs, struct AvibePrefs *shellPrefs)
{
    return AvibePrefsReadFile(prefs, shellPrefs, &AvibeGeneral);
}

static void AvibePrefsWriteBlock(FILE *file, const char *prefix,
                                 const struct AvibePrefs *prefs)
{
    fprintf(file, "%stabsize=%lu\n", prefix, (unsigned long)prefs->tabSize);
    fprintf(file, "%sfontname=%s\n", prefix, prefs->fontName);
    fprintf(file, "%sfontsize=%lu\n", prefix, (unsigned long)prefs->fontSize);
    fprintf(file, "%stextcolor=%s\n", prefix, prefs->textColor);
    fprintf(file, "%sbackgroundcolor=%s\n", prefix, prefs->backgroundColor);
    fprintf(file, "%smarkedcolor=%s\n", prefix, prefs->markedColor);
    fprintf(file, "%scursorwidth=%lu\n", prefix,
            (unsigned long)prefs->cursorWidth);
    fprintf(file, "%scursorblink=%lu\n", prefix,
            (unsigned long)prefs->cursorBlink);
}

static void AvibePrefsWriteGeneral(FILE *file, const struct AvibeGeneralPrefs *g)
{
    ULONG i;

    fprintf(file, "restoresession=%lu\n", (unsigned long)g->restoreSession);
    fprintf(file, "rememberwindow=%lu\n", (unsigned long)g->rememberWindow);
    fprintf(file, "bottompage=%lu\n", (unsigned long)g->bottomPage);
    fprintf(file, "startlinenumbers=%lu\n", (unsigned long)g->startLineNumbers);
    fprintf(file, "startwhitespace=%lu\n", (unsigned long)g->startWhitespace);
    fprintf(file, "startfolding=%lu\n", (unsigned long)g->startFolding);
    fprintf(file, "neweol=%lu\n", (unsigned long)g->newEol);
    fprintf(file, "backup=%lu\n", (unsigned long)g->backupOnSave);
    fprintf(file, "trimtrailing=%lu\n", (unsigned long)g->trimTrailing);
    fprintf(file, "finalnewline=%lu\n", (unsigned long)g->finalNewline);
    fprintf(file, "opendirmode=%lu\n", (unsigned long)g->openDirMode);
    fprintf(file, "opendir=%s\n", g->openDir);
    fprintf(file, "lastdir=%s\n", g->lastDir);
    fprintf(file, "projectdir=%s\n", g->projectDir);
    fprintf(file, "shellpath=%s\n", g->shellPath);
    fprintf(file, "compiler=%s\n", g->compiler);
    fprintf(file, "stdflags=%s\n", g->stdFlags);
    fprintf(file, "sdkinclude=%s\n", g->incDir);
    fprintf(file, "sdklib=%s\n", g->libDir);
    fprintf(file, "saveallonquit=%lu\n", (unsigned long)g->saveAllOnQuit);
    fprintf(file, "autosave=%lu\n", (unsigned long)g->autosaveMinutes);
    fprintf(file, "winleft=%ld\n", (long)g->winLeft);
    fprintf(file, "wintop=%ld\n", (long)g->winTop);
    fprintf(file, "winwidth=%ld\n", (long)g->winWidth);
    fprintf(file, "winheight=%ld\n", (long)g->winHeight);
    fprintf(file, "syn_enabled=%lu\n", (unsigned long)g->syntaxEnabled);
    for (i = 0; i < AVIBE_SYN_COLORS; i++)
        fprintf(file, "%s=%s\n", AvibeSyntaxKeys[i], g->syntaxColors[i]);
}

static BOOL AvibePrefsWriteFile(const struct AvibePrefs *prefs,
                                const struct AvibePrefs *shellPrefs,
                                const struct AvibeGeneralPrefs *general)
{
    FILE *file = fopen(AVIBE_PREFS_FILE, "w");
    int failed;

    if (file == NULL)
        return FALSE;

    AvibePrefsWriteGeneral(file, general);
    AvibePrefsWriteBlock(file, "", prefs);
    AvibePrefsWriteBlock(file, "shell_", shellPrefs);

    failed = ferror(file);
    if (fclose(file) != 0)
        failed = 1;
    return failed == 0;
}

BOOL AvibePrefsSave(const struct AvibePrefs *prefs,
                    const struct AvibePrefs *shellPrefs)
{
    return AvibePrefsWriteFile(prefs, shellPrefs, &AvibeGeneral);
}

void AvibePrefsToEditor(const struct AvibePrefs *prefs,
                        struct AvibeEditorSettings *settings)
{
    memset(settings, 0, sizeof(*settings));

    settings->flags = AVIBE_EDSET_TABSIZE | AVIBE_EDSET_CURSORWIDTH |
                      AVIBE_EDSET_BLINKSPEED | AVIBE_EDSET_TEXTCOLOR |
                      AVIBE_EDSET_BACKGROUND | AVIBE_EDSET_MARKEDCOLOR;
    settings->tabSize = prefs->tabSize;
    settings->cursorWidth = prefs->cursorWidth;
    /* Ein Schritt sind 25 ms; 10 Schritte = Cursor wechselt alle 250 ms. */
    settings->blinkSpeed = prefs->cursorBlink != 0 ? 10 : 0;
    snprintf(settings->textColor, sizeof(settings->textColor), "%s",
             prefs->textColor);
    snprintf(settings->backgroundColor, sizeof(settings->backgroundColor), "%s",
             prefs->backgroundColor);
    snprintf(settings->markedColor, sizeof(settings->markedColor), "%s",
             prefs->markedColor);

    /* Ohne Schriftname gilt die Festbreitenschrift des Systems. */
    if (prefs->fontName[0] != '\0')
    {
        settings->flags |= AVIBE_EDSET_FONT;
        snprintf(settings->fixedFont, sizeof(settings->fixedFont), "%s/%lu",
                 prefs->fontName, (unsigned long)prefs->fontSize);
    }
}

const struct AvibeEditorSettings *AvibePrefsEditorSettings(void)
{
    return &AvibeCurrentEditorSettings;
}

const struct AvibeEditorSettings *AvibePrefsShellSettings(void)
{
    return &AvibeCurrentShellSettings;
}

void AvibePrefsInit(struct AvibePrefsWindow *pw)
{
    if (!AvibePrefsLoad(&pw->prefs, &pw->shellPrefs))
        AVIBE_LOG("Einstellungen: keine Datei, Standardwerte\n");
    AvibePrefsToEditor(&pw->prefs, &AvibeCurrentEditorSettings);
    AvibePrefsToEditor(&pw->shellPrefs, &AvibeCurrentShellSettings);
}

const struct AvibeGeneralPrefs *AvibePrefsGeneral(void)
{
    return &AvibeGeneral;
}

const char *AvibePrefsProjectDir(void)
{
    return AvibeGeneral.projectDir;
}

const char *AvibePrefsShellPath(void)
{
    return AvibeGeneral.shellPath;
}

const struct AvibeToolchain *AvibePrefsToolchain(void)
{
    static struct AvibeToolchain resolved;
    struct AvibeToolchain global;

    memset(&global, 0, sizeof(global));
    snprintf(global.compiler, sizeof(global.compiler), "%s",
             AvibeGeneral.compiler);
    snprintf(global.stdFlags, sizeof(global.stdFlags), "%s",
             AvibeGeneral.stdFlags);
    snprintf(global.incDir, sizeof(global.incDir), "%s", AvibeGeneral.incDir);
    snprintf(global.libDir, sizeof(global.libDir), "%s", AvibeGeneral.libDir);
    AvibeToolchainResolve(&global, NULL, &resolved);
    return &resolved;
}

void AvibePrefsSetProjectDir(CONST_STRPTR dir)
{
    AvibePrefsCopyText(AvibeGeneral.projectDir, sizeof(AvibeGeneral.projectDir),
                       dir != NULL ? dir : "");
}

void AvibePrefsSetProjectInfo(const struct AvibeProjectInfo *info)
{
    AvibeProjectCleanText(AvibeProjectName, sizeof(AvibeProjectName),
                          info != NULL ? info->name : "");
    AvibeProjectCleanText(AvibeProjectMake, sizeof(AvibeProjectMake),
                          info != NULL ? info->make : "");
    AvibeProjectCleanText(AvibeProjectCompiler, sizeof(AvibeProjectCompiler),
                          info != NULL ? info->compiler : "");
    AvibeProjectCleanText(AvibeProjectStdFlags, sizeof(AvibeProjectStdFlags),
                          info != NULL ? info->stdflags : "");
}

BOOL AvibePrefsSyntaxEnabled(void)
{
    return AvibeGeneral.syntaxEnabled != 0;
}

/* "rRRRRRRRR,GGGGGGGG,BBBBBBBB" -> 0xRRGGBB; -1 bei anderen Angaben. */
static LONG AvibePrefsSpecToRgb(const char *spec)
{
    char *end;
    unsigned long channel[3];
    ULONG i;
    const char *p = spec;

    if (p[0] != 'r')
        return -1;
    p++;
    for (i = 0; i < 3; i++)
    {
        channel[i] = strtoul(p, &end, 16);
        if (end == p)
            return -1;
        p = (*end == ',') ? end + 1 : end;
    }
    return (LONG)((((channel[0] >> 24) & 0xff) << 16) |
                  (((channel[1] >> 24) & 0xff) << 8) |
                  ((channel[2] >> 24) & 0xff));
}

const ULONG *AvibePrefsSyntaxTable(void)
{
    ULONG i;

    memset(AvibeSyntaxTable, 0, sizeof(AvibeSyntaxTable));
    if (AvibeGeneral.syntaxEnabled)
    {
        /* Palettenstifte ("m5" usw.) bleiben bei der Textfarbe (Eintrag 0). */
        for (i = 0; i < AVIBE_SYN_COLORS && i + 1 < AVIBE_SYN_TYPES; i++)
        {
            LONG rgb = AvibePrefsSpecToRgb(AvibeGeneral.syntaxColors[i]);

            if (rgb >= 0)
                AvibeSyntaxTable[i + 1] = AVIBE_SYN_RGB((ULONG)rgb);
        }
    }
    return AvibeSyntaxTable;
}

void AvibePrefsInitialPath(char *out, ULONG size, CONST_STRPTR docPath)
{
    const char *dir = NULL;
    ULONG length;

    out[0] = '\0';
    if (AvibeGeneral.openDirMode != 0 && AvibeGeneral.openDir[0] != '\0')
        dir = AvibeGeneral.openDir;
    else if (AvibeGeneral.openDirMode == 0 && AvibeGeneral.lastDir[0] != '\0')
        dir = AvibeGeneral.lastDir;

    if (dir == NULL)
    {
        /* Kein Ordner eingestellt oder gemerkt: Ordner des Dokuments. */
        if (docPath != NULL)
            snprintf(out, size, "%s", docPath);
        return;
    }

    snprintf(out, size, "%s", dir);
    length = (ULONG)strlen(out);
    if (length > 0 && length + 1 < size && out[length - 1] != ':' &&
        out[length - 1] != '/')
    {
        out[length] = '/';
        out[length + 1] = '\0';
    }
}

void AvibePrefsRememberPath(CONST_STRPTR filePath)
{
    const char *p;
    const char *cut = NULL;
    ULONG length;

    if (filePath == NULL)
        return;

    /* Ordner = alles bis zum letzten '/' (ohne ihn) bzw. bis ':' (mit ihm). */
    for (p = filePath; *p != '\0'; p++)
    {
        if (*p == '/' || *p == ':')
            cut = p;
    }
    if (cut == NULL)
        return;

    length = (ULONG)(cut - filePath);
    if (*cut == ':')
        length++;
    if (length == 0 || length >= sizeof(AvibeGeneral.lastDir))
        return;

    memcpy(AvibeGeneral.lastDir, filePath, length);
    AvibeGeneral.lastDir[length] = '\0';
}

void AvibePrefsSaveState(struct AvibePrefsWindow *pw, Object *window)
{
    struct AvibePrefs saved;
    struct AvibePrefs savedShell;
    struct AvibeGeneralPrefs savedGeneral;
    ULONG left = 0, top = 0, width = 0, height = 0;

    /* Gespeicherte Werte lesen: nur Ordner und Fenster kommen aus dem Lauf. */
    AvibePrefsReadFile(&saved, &savedShell, &savedGeneral);
    memcpy(savedGeneral.lastDir, AvibeGeneral.lastDir,
           sizeof(savedGeneral.lastDir));
    memcpy(savedGeneral.projectDir, AvibeGeneral.projectDir,
           sizeof(savedGeneral.projectDir));

    if (AvibeGeneral.rememberWindow && window != NULL)
    {
        GetAttr(MUIA_Window_LeftEdge, window, &left);
        GetAttr(MUIA_Window_TopEdge, window, &top);
        GetAttr(MUIA_Window_Width, window, &width);
        GetAttr(MUIA_Window_Height, window, &height);
        if (width >= 200 && height >= 150)
        {
            savedGeneral.winLeft = (LONG)left;
            savedGeneral.winTop = (LONG)top;
            savedGeneral.winWidth = (LONG)width;
            savedGeneral.winHeight = (LONG)height;
        }
    }

    (void)pw;
    if (!AvibePrefsWriteFile(&saved, &savedShell, &savedGeneral))
        AVIBE_LOG("Einstellungen: Zustand konnte nicht gesichert werden\n");
}

/* ------------------------------------------------------------------------ */
/* Fenster                                                                  */
/* ------------------------------------------------------------------------ */

static Object *AvibePrefsNewPen(CONST_STRPTR title)
{
    return PoppenObject,
        MUIA_Window_Title, title,
        MUIA_CycleChain, TRUE,
    End;
}

static Object *AvibePrefsNewSlider(LONG low, LONG high, LONG value)
{
    return SliderObject,
        MUIA_Numeric_Min, low,
        MUIA_Numeric_Max, high,
        MUIA_Numeric_Value, value,
        MUIA_CycleChain, TRUE,
    End;
}

/*
 * Seite mit den Bedienelementen fuer Editor oder Shell. fontButton liefert
 * den Knopf "Waehlen..." zurueck, damit der Aufrufer ihn mit seiner ReturnID
 * verbinden kann. Die Shell hat keine Tabbreite.
 */
static Object *AvibePrefsBuildPage(struct AvibePrefsControls *c, BOOL withTab,
                                   Object **fontButton)
{
    Object *page;
    Object *tabRowLabel = NULL;

    memset(c, 0, sizeof(*c));
    if (withTab)
        c->tabSlider = AvibePrefsNewSlider(2, 12, 4);
    c->fontSizeSlider = AvibePrefsNewSlider(4, 48, 8);
    c->cursorSlider = AvibePrefsNewSlider(1, 6, 6);
    c->textPen = AvibePrefsNewPen(MSG(MSG_TEXT_COLOR));
    c->backgroundPen = AvibePrefsNewPen(MSG(MSG_BACKGROUND_COLOR));
    c->markedPen = AvibePrefsNewPen(MSG(MSG_SELECTION_COLOR));
    if (withTab)
        tabRowLabel = Label(MSG(MSG_TAB_WIDTH));

    page = VGroup,
        GroupFrame,
        Child, ColGroup(2),
            Child, withTab ? tabRowLabel : (Object *)HSpace(0),
            Child, withTab ? c->tabSlider : (Object *)HSpace(0),
            Child, Label(MSG(MSG_FONT_2)),
            Child, HGroup,
                Child, c->fontString = StringObject,
                    StringFrame,
                    MUIA_String_MaxLen, AVIBE_PREFS_FONTLEN,
                    MUIA_CycleChain, TRUE,
                End,
                Child, *fontButton = SimpleButton(MSG(MSG_CHOOSE)),
            End,
            Child, Label(MSG(MSG_FONT_SIZE)),
            Child, c->fontSizeSlider,
            Child, Label(MSG(MSG_TEXT_COLOR_2)),
            Child, c->textPen,
            Child, Label(MSG(MSG_BACKGROUND)),
            Child, c->backgroundPen,
            Child, Label(MSG(MSG_SELECTION)),
            Child, c->markedPen,
            Child, Label(MSG(MSG_CURSOR_WIDTH)),
            Child, c->cursorSlider,
            Child, Label(MSG(MSG_CURSOR_BLINKS)),
            Child, HGroup,
                Child, c->blinkCheck = CheckMark(FALSE),
                Child, HSpace(0),
            End,
        End,
        Child, HVSpace,
    End;

    return page;
}

/* Seite "Allgemein". */
static Object *AvibePrefsBuildGeneralPage(struct AvibeGeneralControls *c)
{
    memset(c, 0, sizeof(*c));

    return HGroup,
        GroupFrame,
        Child, VGroup,
            Child, VGroup,
                GroupFrameT(MSG(MSG_START)),
                Child, HGroup,
                    Child, c->restoreCheck = CheckMark(TRUE),
                    Child, LLabel(MSG(MSG_REMEMBER_AND_REOPEN_OPEN_DOCUMENTS)),
                End,
                Child, HGroup,
                    Child, c->rememberCheck = CheckMark(FALSE),
                    Child, LLabel(MSG(MSG_REMEMBER_WINDOW_POSITION_AND_SIZE)),
                End,
                Child, HGroup,
                    Child, Label(MSG(MSG_PAGE_BOTTOM)),
                    Child, c->bottomCycle = CycleObject,
                        MUIA_Cycle_Entries, AvibePrefsBottomPages,
                        MUIA_CycleChain, TRUE,
                    End,
                End,
                Child, HGroup,
                    Child, c->lineNumbersCheck = CheckMark(FALSE),
                    Child, LLabel(MSG(MSG_SHOW_LINE_NUMBERS)),
                End,
                Child, HGroup,
                    Child, c->whitespaceCheck = CheckMark(FALSE),
                    Child, LLabel(MSG(MSG_MAKE_SPACES_AND_TABS_VISIBLE)),
                End,
                Child, HGroup,
                    Child, c->foldingCheck = CheckMark(TRUE),
                    Child, LLabel(MSG(MSG_ENABLE_CODE_FOLDING)),
                End,
            End,
            Child, VGroup,
                GroupFrameT(MSG(MSG_QUIT_AND_SAVE)),
                Child, HGroup,
                    Child, c->quitCheck = CheckMark(FALSE),
                    Child, LLabel(MSG(MSG_SAVE_WITHOUT_ASKING_WHEN_QUITTING)),
                End,
                Child, HGroup,
                    Child, Label(MSG(MSG_AUTOSAVE_MINUTES_0_OFF)),
                    Child, c->autosaveSlider = AvibePrefsNewSlider(0, 60, 0),
                End,
            End,
        End,
        Child, VGroup,
            Child, VGroup,
                GroupFrameT(MSG(MSG_FILES)),
                Child, HGroup,
                    Child, Label(MSG(MSG_NEW_DOCUMENT_LINE_ENDING)),
                    Child, c->eolCycle = CycleObject,
                        MUIA_Cycle_Entries, AvibePrefsEolNames,
                        MUIA_CycleChain, TRUE,
                    End,
                End,
                Child, HGroup,
                    Child, c->backupCheck = CheckMark(FALSE),
                    Child, LLabel(MSG(MSG_CREATE_A_BACKUP_COPY_BAK)),
                End,
                Child, HGroup,
                    Child, c->trimCheck = CheckMark(FALSE),
                    Child, LLabel(MSG(MSG_REMOVE_TRAILING_WHITESPACE)),
                End,
                Child, HGroup,
                    Child, c->finalNewlineCheck = CheckMark(FALSE),
                    Child, LLabel(MSG(MSG_END_FILE_WITH_A_LINE)),
                End,
            End,
            Child, VGroup,
                GroupFrameT(MSG(MSG_FILE_REQUESTER)),
                Child, HGroup,
                    Child, Label(MSG(MSG_STARTS_IN)),
                    Child, c->dirCycle = CycleObject,
                        MUIA_Cycle_Entries, AvibePrefsDirModes,
                        MUIA_CycleChain, TRUE,
                    End,
                End,
                Child, PopaslObject,
                    MUIA_Popasl_Type, ASL_FileRequest,
                    ASLFR_DrawersOnly, TRUE,
                    ASLFR_TitleText, MSG(MSG_CHOOSE_FOLDER),
                    MUIA_Popstring_String, c->dirString = StringObject,
                        StringFrame,
                        MUIA_String_MaxLen, AVIBE_PREFS_DIRLEN,
                        MUIA_CycleChain, TRUE,
                    End,
                    MUIA_Popstring_Button, PopButton(MUII_PopDrawer),
                End,
            End,
            Child, HVSpace,
        End,
    End;
}

/* Seite "Development": Projektordner, Name und Make-Befehl. */
static Object *AvibePrefsBuildDevPage(struct AvibeDevControls *c)
{
    memset(c, 0, sizeof(*c));

    return VGroup,
        GroupFrame,
        Child, VGroup,
            GroupFrameT(MSG(MSG_PROJECT)),
            Child, ColGroup(2),
                Child, Label(MSG(MSG_PROJECT_FOLDER_2)),
                Child, PopaslObject,
                    MUIA_Popasl_Type, ASL_FileRequest,
                    ASLFR_DrawersOnly, TRUE,
                    ASLFR_TitleText, MSG(MSG_CHOOSE_PROJECT_FOLDER),
                    MUIA_Popstring_String, c->projectString = StringObject,
                        StringFrame,
                        MUIA_String_MaxLen, AVIBE_PREFS_DIRLEN,
                        MUIA_CycleChain, TRUE,
                    End,
                    MUIA_Popstring_Button, PopButton(MUII_PopDrawer),
                End,
                Child, Label(MSG(MSG_PROJECT_NAME)),
                Child, c->nameString = StringObject,
                    StringFrame,
                    MUIA_String_MaxLen, AVIBE_PROJECT_NAMELEN,
                    MUIA_CycleChain, TRUE,
                End,
                Child, Label(MSG(MSG_MAKE_COMMAND)),
                Child, c->makeString = StringObject,
                    StringFrame,
                    MUIA_String_MaxLen, AVIBE_PROJECT_MAKELEN,
                    MUIA_CycleChain, TRUE,
                End,
                Child, Label(MSG(MSG_COMPILER_PROJECT)),
                Child, c->projCompilerString = StringObject,
                    StringFrame,
                    MUIA_String_MaxLen, AVIBE_PROJECT_TARGETLEN,
                    MUIA_CycleChain, TRUE,
                End,
                Child, Label(MSG(MSG_OPTIONS_PROJECT)),
                Child, c->projFlagsString = StringObject,
                    StringFrame,
                    MUIA_String_MaxLen, AVIBE_PROJECT_FLAGSLEN,
                    MUIA_CycleChain, TRUE,
                End,
            End,
            Child, TextObject,
                MUIA_Text_Contents,
                MSG(MSG_THE_PROJECT_TREE_SHOWS_THE),
            End,
        End,
        Child, VGroup,
            GroupFrameT(MSG(MSG_SHELL)),
            Child, ColGroup(2),
                Child, Label(MSG(MSG_ADDITIONAL_PATHS)),
                Child, c->pathString = StringObject,
                    StringFrame,
                    MUIA_String_MaxLen, AVIBE_PREFS_DIRLEN,
                    MUIA_CycleChain, TRUE,
                End,
            End,
            Child, TextObject,
                MUIA_Text_Contents,
                MSG(MSG_DIRECTORIES_WITH_COMMANDS_E_G),
            End,
        End,
        Child, VGroup,
            GroupFrameT(MSG(MSG_COMPILER_AND_SDK)),
            Child, ColGroup(2),
                Child, Label(MSG(MSG_COMPILER)),
                Child, c->compilerString = StringObject,
                    StringFrame,
                    MUIA_String_MaxLen, 64,
                    MUIA_CycleChain, TRUE,
                End,
                Child, Label(MSG(MSG_DEFAULT_OPTIONS)),
                Child, c->flagsString = StringObject,
                    StringFrame,
                    MUIA_String_MaxLen, 96,
                    MUIA_CycleChain, TRUE,
                End,
                Child, Label(MSG(MSG_INCLUDE_FOLDERS)),
                Child, c->incString = StringObject,
                    StringFrame,
                    MUIA_String_MaxLen, AVIBE_PREFS_DIRLEN,
                    MUIA_CycleChain, TRUE,
                End,
                Child, Label(MSG(MSG_LIBRARY_FOLDERS)),
                Child, c->libString = StringObject,
                    StringFrame,
                    MUIA_String_MaxLen, AVIBE_PREFS_DIRLEN,
                    MUIA_CycleChain, TRUE,
                End,
            End,
            Child, HGroup,
                Child, c->detectButton = SimpleButton(MSG(MSG_DETECT_SDK)),
                Child, c->sdkText = TextObject,
                    TextFrame,
                    MUIA_Text_Contents, MSG(MSG_SDK_NOT_CHECKED_YET),
                End,
            End,
            Child, TextObject,
                MUIA_Text_Contents,
                MSG(MSG_THE_COMPILER_AND_THE_DEFAULT),
            End,
        End,
        Child, HVSpace,
    End;
}

static Object *AvibePrefsBuildSyntaxPage(struct AvibeSyntaxControls *c)
{
    Object *colors;
    ULONG i;

    memset(c, 0, sizeof(*c));

    colors = ColGroup(4),
        GroupFrameT(MSG(MSG_COLORS)),
    End;
    if (colors == NULL)
        return NULL;

    for (i = 0; i < AVIBE_SYN_COLORS; i++)
    {
        c->pens[i] = AvibePrefsNewPen((CONST_STRPTR)AvibeSyntaxLabels[i]);
        if (c->pens[i] == NULL)
        {
            MUI_DisposeObject(colors);
            return NULL;
        }
        DoMethod(colors, OM_ADDMEMBER,
                 Label((CONST_STRPTR)AvibeSyntaxLabels[i]));
        DoMethod(colors, OM_ADDMEMBER, c->pens[i]);
    }

    return VGroup,
        GroupFrame,
        Child, HGroup,
            Child, c->enabledCheck = CheckMark(TRUE),
            Child, LLabel(MSG(MSG_ENABLE_SYNTAX_HIGHLIGHTING_BY_FILE)),
        End,
        Child, colors,
        Child, HVSpace,
    End;
}

static BOOL AvibePrefsSyntaxValid(const struct AvibeSyntaxControls *c)
{
    ULONG i;

    if (c->enabledCheck == NULL)
        return FALSE;
    for (i = 0; i < AVIBE_SYN_COLORS; i++)
        if (c->pens[i] == NULL)
            return FALSE;
    return TRUE;
}

static BOOL AvibePrefsGeneralValid(const struct AvibeGeneralControls *c)
{
    return c->restoreCheck != NULL && c->rememberCheck != NULL &&
           c->bottomCycle != NULL && c->lineNumbersCheck != NULL &&
           c->whitespaceCheck != NULL && c->foldingCheck != NULL &&
           c->eolCycle != NULL && c->backupCheck != NULL &&
           c->trimCheck != NULL && c->finalNewlineCheck != NULL &&
           c->dirCycle != NULL && c->dirString != NULL &&
           c->quitCheck != NULL && c->autosaveSlider != NULL;
}

static BOOL AvibePrefsControlsValid(const struct AvibePrefsControls *c,
                                    BOOL withTab)
{
    return c->fontString != NULL && c->fontSizeSlider != NULL &&
           c->textPen != NULL && c->backgroundPen != NULL &&
           c->markedPen != NULL && c->cursorSlider != NULL &&
           c->blinkCheck != NULL && (!withTab || c->tabSlider != NULL);
}

Object *AvibePrefsCreateWindow(struct AvibePrefsWindow *pw)
{
    Object *window;
    Object *pageList;
    Object *pages;
    Object *generalPage;
    Object *editorPage;
    Object *shellPage;
    Object *syntaxPage;
    Object *devPage;
    Object *editorFontButton = NULL;
    Object *shellFontButton = NULL;
    Object *applyButton;
    Object *saveButton;
    Object *closeButton;
    Object *resetButton;

    AvibePrefsInitTexts();
    AvibePrefsInitSyntaxLabels();

    generalPage = AvibePrefsBuildGeneralPage(&pw->generalControls);
    editorPage = AvibePrefsBuildPage(&pw->editorControls, TRUE,
                                     &editorFontButton);
    shellPage = AvibePrefsBuildPage(&pw->shellControls, FALSE,
                                    &shellFontButton);
    syntaxPage = AvibePrefsBuildSyntaxPage(&pw->syntaxControls);
    devPage = AvibePrefsBuildDevPage(&pw->devControls);
    if (generalPage == NULL || editorPage == NULL || shellPage == NULL ||
        syntaxPage == NULL || devPage == NULL ||
        pw->devControls.projectString == NULL ||
        pw->devControls.nameString == NULL ||
        pw->devControls.makeString == NULL ||
        pw->devControls.projCompilerString == NULL ||
        pw->devControls.projFlagsString == NULL ||
        pw->devControls.pathString == NULL ||
        pw->devControls.compilerString == NULL ||
        pw->devControls.flagsString == NULL ||
        pw->devControls.incString == NULL ||
        pw->devControls.libString == NULL ||
        pw->devControls.detectButton == NULL ||
        pw->devControls.sdkText == NULL ||
        !AvibePrefsSyntaxValid(&pw->syntaxControls) ||
        !AvibePrefsGeneralValid(&pw->generalControls) ||
        !AvibePrefsControlsValid(&pw->editorControls, TRUE) ||
        !AvibePrefsControlsValid(&pw->shellControls, FALSE) ||
        editorFontButton == NULL || shellFontButton == NULL)
    {
        if (generalPage != NULL)
            MUI_DisposeObject(generalPage);
        if (editorPage != NULL)
            MUI_DisposeObject(editorPage);
        if (shellPage != NULL)
            MUI_DisposeObject(shellPage);
        if (syntaxPage != NULL)
            MUI_DisposeObject(syntaxPage);
        if (devPage != NULL)
            MUI_DisposeObject(devPage);
        return NULL;
    }

    window = WindowObject,
        MUIA_Window_Title, MSG(MSG_AVIBE_SETTINGS),
        MUIA_Window_Width, 860,
        MUIA_Window_Height, 460,
        WindowContents, VGroup,
            /* Kopfzeile */
            Child, TextObject,
                TextFrame,
                MUIA_Background, MUII_TextBack,
                MUIA_Text_PreParse, "\33c\33b",
                MUIA_Text_Contents, MSG(MSG_AVIBE_SETTINGS),
                MUIA_VertWeight, 0,
            End,
            /* links die Seitenliste, rechts die gewaehlte Seite */
            Child, HGroup,
                Child, ListviewObject,
                    /* Breite nach dem laengsten Eintrag: kein waagerechter
                       Rollbalken, der Rest gehoert der Seite. */
                    MUIA_HorizWeight, 0,
                    MUIA_Listview_List, pageList = ListObject,
                        InputListFrame,
                        MUIA_List_AdjustWidth, TRUE,
                        MUIA_List_SourceArray, AvibePrefsPageNames,
                        MUIA_CycleChain, TRUE,
                    End,
                End,
                Child, pages = GroupObject,
                    MUIA_HorizWeight, 100,
                    MUIA_Group_PageMode, TRUE,
                    Child, generalPage,
                    Child, editorPage,
                    Child, shellPage,
                    Child, syntaxPage,
                    Child, devPage,
                End,
            End,
            /* Knopfleiste */
            Child, HGroup,
                Child, applyButton = SimpleButton(MSG(MSG_APPLY)),
                Child, saveButton = SimpleButton(MSG(MSG_SAVE)),
                Child, closeButton = SimpleButton(MSG(MSG_CLOSE)),
                Child, HSpace(0),
                Child, resetButton = SimpleButton(MSG(MSG_RESET)),
            End,
        End,
    End;

    if (window == NULL || pageList == NULL || pages == NULL ||
        applyButton == NULL || saveButton == NULL || closeButton == NULL ||
        resetButton == NULL)
    {
        if (window != NULL)
            MUI_DisposeObject(window);
        return NULL;
    }

    pw->window = window;
    pw->pageList = pageList;
    pw->pages = pages;

    /* Seitenwechsel: Auswahl in der Liste schaltet die Seite um. */
    DoMethod(pageList, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime,
             pages, 3, MUIM_Set, MUIA_Group_ActivePage, MUIV_TriggerValue);
    set(pageList, MUIA_List_Active, AVIBE_PREFS_PAGE_GENERAL);
    set(pages, MUIA_Group_ActivePage, AVIBE_PREFS_PAGE_GENERAL);

    DoMethod(applyButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_PREFS_APPLY);
    DoMethod(saveButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_PREFS_SAVE);
    DoMethod(closeButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_PREFS_CLOSE);
    DoMethod(resetButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_PREFS_RESET);
    DoMethod(editorFontButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_PREFS_FONT);
    DoMethod(pw->devControls.detectButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_PREFS_DETECT);
    DoMethod(shellFontButton, MUIM_Notify, MUIA_Pressed, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_PREFS_SHELLFONT);
    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID,
             AVIBE_ID_PREFS_CLOSE);
    return window;
}

void AvibePrefsAttach(struct AvibePrefsWindow *pw, Object *app)
{
    pw->app = app;
}

static void AvibePrefsGeneralToControls(const struct AvibeGeneralControls *c,
                                        const struct AvibeGeneralPrefs *g)
{
    set(c->restoreCheck, MUIA_Selected, g->restoreSession != 0);
    set(c->rememberCheck, MUIA_Selected, g->rememberWindow != 0);
    set(c->bottomCycle, MUIA_Cycle_Active, g->bottomPage);
    set(c->lineNumbersCheck, MUIA_Selected, g->startLineNumbers != 0);
    set(c->whitespaceCheck, MUIA_Selected, g->startWhitespace != 0);
    set(c->foldingCheck, MUIA_Selected, g->startFolding != 0);
    set(c->eolCycle, MUIA_Cycle_Active, g->newEol);
    set(c->backupCheck, MUIA_Selected, g->backupOnSave != 0);
    set(c->trimCheck, MUIA_Selected, g->trimTrailing != 0);
    set(c->finalNewlineCheck, MUIA_Selected, g->finalNewline != 0);
    set(c->dirCycle, MUIA_Cycle_Active, g->openDirMode);
    set(c->dirString, MUIA_String_Contents, g->openDir);
    set(c->quitCheck, MUIA_Selected, g->saveAllOnQuit != 0);
    set(c->autosaveSlider, MUIA_Numeric_Value, g->autosaveMinutes);
}

static void AvibePrefsSyntaxToControls(const struct AvibeSyntaxControls *c,
                                       const struct AvibeGeneralPrefs *g)
{
    struct MUI_PenSpec spec;
    ULONG i;

    set(c->enabledCheck, MUIA_Selected, g->syntaxEnabled != 0);
    for (i = 0; i < AVIBE_SYN_COLORS; i++)
    {
        memset(&spec, 0, sizeof(spec));
        snprintf(spec.buf, sizeof(spec.buf), "%s", g->syntaxColors[i]);
        set(c->pens[i], MUIA_Pendisplay_Spec, (ULONG)&spec);
    }
}

static void AvibePrefsDevToControls(const struct AvibeDevControls *c,
                                    const struct AvibeGeneralPrefs *g)
{
    set(c->projectString, MUIA_String_Contents, g->projectDir);
    set(c->nameString, MUIA_String_Contents, AvibeProjectName);
    set(c->makeString, MUIA_String_Contents, AvibeProjectMake);
    set(c->projCompilerString, MUIA_String_Contents, AvibeProjectCompiler);
    set(c->projFlagsString, MUIA_String_Contents, AvibeProjectStdFlags);
    set(c->pathString, MUIA_String_Contents, g->shellPath);
    set(c->compilerString, MUIA_String_Contents, g->compiler);
    set(c->flagsString, MUIA_String_Contents, g->stdFlags);
    set(c->incString, MUIA_String_Contents, g->incDir);
    set(c->libString, MUIA_String_Contents, g->libDir);
}

static ULONG AvibePrefsGetValue(Object *object, ULONG attribute)
{
    ULONG value = 0;

    GetAttr(attribute, object, &value);
    return value;
}

/* Werte der Seite "Allgemein" lesen; lastDir und Fenster bleiben unberuehrt. */
static void AvibePrefsGeneralFromControls(const struct AvibeGeneralControls *c,
                                          struct AvibeGeneralPrefs *g)
{
    ULONG dir;

    g->restoreSession = AvibePrefsGetValue(c->restoreCheck, MUIA_Selected) != 0;
    g->rememberWindow = AvibePrefsGetValue(c->rememberCheck, MUIA_Selected) != 0;
    g->bottomPage = AvibePrefsGetValue(c->bottomCycle, MUIA_Cycle_Active);
    g->startLineNumbers =
        AvibePrefsGetValue(c->lineNumbersCheck, MUIA_Selected) != 0;
    g->startWhitespace =
        AvibePrefsGetValue(c->whitespaceCheck, MUIA_Selected) != 0;
    g->startFolding = AvibePrefsGetValue(c->foldingCheck, MUIA_Selected) != 0;
    g->newEol = AvibePrefsGetValue(c->eolCycle, MUIA_Cycle_Active);
    g->backupOnSave = AvibePrefsGetValue(c->backupCheck, MUIA_Selected) != 0;
    g->trimTrailing = AvibePrefsGetValue(c->trimCheck, MUIA_Selected) != 0;
    g->finalNewline =
        AvibePrefsGetValue(c->finalNewlineCheck, MUIA_Selected) != 0;
    g->openDirMode = AvibePrefsGetValue(c->dirCycle, MUIA_Cycle_Active);
    dir = AvibePrefsGetValue(c->dirString, MUIA_String_Contents);
    if (dir != 0)
        AvibePrefsCopyText(g->openDir, sizeof(g->openDir), (const char *)dir);
    g->saveAllOnQuit = AvibePrefsGetValue(c->quitCheck, MUIA_Selected) != 0;
    g->autosaveMinutes = AvibePrefsGetValue(c->autosaveSlider,
                                            MUIA_Numeric_Value);
    AvibePrefsSanitizeGeneral(g);
}

/* Projektordner aus der Seite "Development" lesen. */
static void AvibePrefsDevFromControls(const struct AvibeDevControls *c,
                                      struct AvibeGeneralPrefs *g)
{
    ULONG dir = AvibePrefsGetValue(c->projectString, MUIA_String_Contents);

    if (dir != 0)
        AvibePrefsCopyText(g->projectDir, sizeof(g->projectDir),
                           (const char *)dir);
    else
        g->projectDir[0] = '\0';

    dir = AvibePrefsGetValue(c->pathString, MUIA_String_Contents);
    if (dir != 0)
        AvibePrefsCopyText(g->shellPath, sizeof(g->shellPath),
                           (const char *)dir);
    else
        g->shellPath[0] = '\0';

    dir = AvibePrefsGetValue(c->compilerString, MUIA_String_Contents);
    AvibePrefsCopyText(g->compiler, sizeof(g->compiler),
                       dir != 0 ? (const char *)dir : "");
    dir = AvibePrefsGetValue(c->flagsString, MUIA_String_Contents);
    AvibePrefsCopyText(g->stdFlags, sizeof(g->stdFlags),
                       dir != 0 ? (const char *)dir : "");
    dir = AvibePrefsGetValue(c->incString, MUIA_String_Contents);
    AvibePrefsCopyText(g->incDir, sizeof(g->incDir),
                       dir != 0 ? (const char *)dir : "");
    dir = AvibePrefsGetValue(c->libString, MUIA_String_Contents);
    AvibePrefsCopyText(g->libDir, sizeof(g->libDir),
                       dir != 0 ? (const char *)dir : "");
}

/* Existiert dieser Pfad? (fuer die SDK-Erkennung) */
static BOOL AvibePrefsPathExists(const char *path, void *context)
{
    BPTR lock = Lock(path, SHARED_LOCK);

    (void)context;
    if (lock == ZERO)
        return FALSE;
    UnLock(lock);
    return TRUE;
}

/* "SDK erkennen": SDK: durchsuchen, Felder fuellen, Ergebnis anzeigen. */
static void AvibePrefsDetectSdk(const struct AvibeDevControls *c)
{
    struct AvibeSdkInfo sdk;
    char report[1100];

    AvibeToolchainDetect("SDK:", AvibePrefsPathExists, NULL, &sdk);
    AvibeToolchainReport(&sdk, report, sizeof(report));
    if (sdk.incDir[0] != '\0')
        set(c->incString, MUIA_String_Contents, sdk.incDir);
    if (sdk.libDir[0] != '\0')
        set(c->libString, MUIA_String_Contents, sdk.libDir);
    set(c->sdkText, MUIA_Text_Contents, report);
}

void AvibePrefsDevelopmentInfo(const struct AvibePrefsWindow *pw,
                               struct AvibeProjectInfo *info)
{
    ULONG value = AvibePrefsGetValue(pw->devControls.nameString,
                                     MUIA_String_Contents);

    memset(info, 0, sizeof(*info));
    AvibeProjectCleanText(info->name, sizeof(info->name),
                          value != 0 ? (const char *)value : "");
    value = AvibePrefsGetValue(pw->devControls.makeString, MUIA_String_Contents);
    AvibeProjectCleanText(info->make, sizeof(info->make),
                          value != 0 ? (const char *)value : "");
    value = AvibePrefsGetValue(pw->devControls.projCompilerString,
                               MUIA_String_Contents);
    AvibeProjectCleanText(info->compiler, sizeof(info->compiler),
                          value != 0 ? (const char *)value : "");
    value = AvibePrefsGetValue(pw->devControls.projFlagsString,
                               MUIA_String_Contents);
    AvibeProjectCleanText(info->stdflags, sizeof(info->stdflags),
                          value != 0 ? (const char *)value : "");
}

/* Bedienelemente mit Werten fuellen. */
static void AvibePrefsToControls(const struct AvibePrefsControls *c,
                                 const struct AvibePrefs *prefs)
{
    struct MUI_PenSpec spec;

    if (c->tabSlider != NULL)
        set(c->tabSlider, MUIA_Numeric_Value, prefs->tabSize);
    set(c->fontString, MUIA_String_Contents, prefs->fontName);
    set(c->fontSizeSlider, MUIA_Numeric_Value, prefs->fontSize);
    set(c->cursorSlider, MUIA_Numeric_Value, prefs->cursorWidth);
    set(c->blinkCheck, MUIA_Selected, prefs->cursorBlink != 0 ? TRUE : FALSE);

    memset(&spec, 0, sizeof(spec));
    snprintf(spec.buf, sizeof(spec.buf), "%s", prefs->textColor);
    set(c->textPen, MUIA_Pendisplay_Spec, (ULONG)&spec);
    memset(&spec, 0, sizeof(spec));
    snprintf(spec.buf, sizeof(spec.buf), "%s", prefs->backgroundColor);
    set(c->backgroundPen, MUIA_Pendisplay_Spec, (ULONG)&spec);
    memset(&spec, 0, sizeof(spec));
    snprintf(spec.buf, sizeof(spec.buf), "%s", prefs->markedColor);
    set(c->markedPen, MUIA_Pendisplay_Spec, (ULONG)&spec);
}

static void AvibePrefsReadPen(Object *pen, char *dest, ULONG size)
{
    ULONG spec = 0;

    GetAttr(MUIA_Pendisplay_Spec, pen, &spec);
    if (spec != 0)
    {
        char text[AVIBE_PREFS_PENLEN];

        /* buf ist nicht zwingend nullterminiert: begrenzt kopieren. */
        memcpy(text, ((struct MUI_PenSpec *)spec)->buf, sizeof(text));
        text[sizeof(text) - 1] = '\0';
        AvibePrefsCopyText(dest, size, text);
    }
}

static void AvibePrefsSyntaxFromControls(const struct AvibeSyntaxControls *c,
                                         struct AvibeGeneralPrefs *g)
{
    ULONG i;

    g->syntaxEnabled = AvibePrefsGetValue(c->enabledCheck, MUIA_Selected) != 0;
    for (i = 0; i < AVIBE_SYN_COLORS; i++)
        AvibePrefsReadPen(c->pens[i], g->syntaxColors[i],
                          sizeof(g->syntaxColors[i]));
    AvibePrefsSanitizeSyntax(g);
}

/* Werte aus den Bedienelementen lesen. */
static void AvibePrefsFromControls(const struct AvibePrefsControls *c,
                                   struct AvibePrefs *prefs)
{
    ULONG value = 0;

    if (c->tabSlider != NULL)
    {
        GetAttr(MUIA_Numeric_Value, c->tabSlider, &value);
        prefs->tabSize = value;
    }

    value = 0;
    GetAttr(MUIA_String_Contents, c->fontString, &value);
    if (value != 0)
    {
        char name[AVIBE_PREFS_FONTLEN];
        ULONG length;

        AvibePrefsCopyText(name, sizeof(name), (const char *)value);
        /* ".font" und eine Groessenangabe "/8" gehoeren nicht in den Namen. */
        length = (ULONG)strlen(name);
        if (length > 5 && strcmp(name + length - 5, ".font") == 0)
            name[length - 5] = '\0';
        {
            char *slash = strchr(name, '/');

            if (slash != NULL)
                *slash = '\0';
        }
        snprintf(prefs->fontName, sizeof(prefs->fontName), "%s", name);
    }

    value = 0;
    GetAttr(MUIA_Numeric_Value, c->fontSizeSlider, &value);
    prefs->fontSize = value;

    AvibePrefsReadPen(c->textPen, prefs->textColor, sizeof(prefs->textColor));
    AvibePrefsReadPen(c->backgroundPen, prefs->backgroundColor,
                      sizeof(prefs->backgroundColor));
    AvibePrefsReadPen(c->markedPen, prefs->markedColor,
                      sizeof(prefs->markedColor));

    value = 0;
    GetAttr(MUIA_Numeric_Value, c->cursorSlider, &value);
    prefs->cursorWidth = value;

    value = 0;
    GetAttr(MUIA_Selected, c->blinkCheck, &value);
    prefs->cursorBlink = value != 0 ? 1 : 0;

    AvibePrefsSanitize(prefs);
}

/* Felder der Seite "Development" nachfuehren (Projekt per Menue geaendert). */
void AvibePrefsRefreshDevelopment(struct AvibePrefsWindow *pw)
{
    if (pw->window != NULL)
        AvibePrefsDevToControls(&pw->devControls, &AvibeGeneral);
}

void AvibePrefsShow(struct AvibePrefsWindow *pw)
{
    if (pw->window == NULL)
        return;

    AvibePrefsGeneralToControls(&pw->generalControls, &AvibeGeneral);
    AvibePrefsToControls(&pw->editorControls, &pw->prefs);
    AvibePrefsToControls(&pw->shellControls, &pw->shellPrefs);
    AvibePrefsSyntaxToControls(&pw->syntaxControls, &AvibeGeneral);
    AvibePrefsDevToControls(&pw->devControls, &AvibeGeneral);
    set(pw->window, MUIA_Window_Open, TRUE);
    DoMethod(pw->window, MUIM_Window_ToFront);
}

/* Schriftdialog (nur Festbreitenschriften); Ergebnis in die Bedienelemente. */
static void AvibePrefsChooseFont(struct AvibePrefsWindow *pw,
                                 const struct AvibePrefsControls *c)
{
    struct FontRequester *requester;
    ULONG rawWindow = 0;
    ULONG size = 8;
    ULONG current = 0;
    char name[AVIBE_PREFS_FONTLEN + 8];

    GetAttr(MUIA_Window_Window, pw->window, &rawWindow);
    GetAttr(MUIA_Numeric_Value, c->fontSizeSlider, &size);
    GetAttr(MUIA_String_Contents, c->fontString, &current);

    snprintf(name, sizeof(name), "%s.font",
             (current != 0 && ((const char *)current)[0] != '\0')
                 ? (const char *)current : "topaz");

    requester = (struct FontRequester *)MUI_AllocAslRequestTags(ASL_FontRequest,
        TAG_DONE);
    if (requester == NULL)
    {
        AvibeUiShowMessage(pw->app, pw->window, MSG(MSG_FONT),
                           MSG(MSG_THE_FONT_REQUESTER_COULD_NOT));
        return;
    }

    if (MUI_AslRequestTags(requester,
            ASLFO_Window, rawWindow,
            ASLFO_SleepWindow, TRUE,
            ASLFO_TitleText, MSG(MSG_CHOOSE_FIXED_WIDTH_FONT),
            ASLFO_FixedWidthOnly, TRUE,
            ASLFO_InitialName, name,
            ASLFO_InitialSize, (LONG)size,
            TAG_DONE))
    {
        if (requester->fo_Attr.ta_Name != NULL)
        {
            char chosen[AVIBE_PREFS_FONTLEN];
            ULONG length;

            AvibePrefsCopyText(chosen, sizeof(chosen),
                               requester->fo_Attr.ta_Name);
            length = (ULONG)strlen(chosen);
            if (length > 5 && strcmp(chosen + length - 5, ".font") == 0)
                chosen[length - 5] = '\0';
            set(c->fontString, MUIA_String_Contents, chosen);
            set(c->fontSizeSlider, MUIA_Numeric_Value,
                (ULONG)AvibePrefsClamp(requester->fo_Attr.ta_YSize, 4, 48));
        }
    }

    MUI_FreeAslRequest(requester);
}

/*
 * Das Hauptfenster wird beim Anwenden neu geoeffnet und kommt dabei nach
 * vorn; das Einstellungsfenster soll oben bleiben, solange es offen ist.
 */
void AvibePrefsToFront(struct AvibePrefsWindow *pw)
{
    ULONG open = 0;

    if (pw == NULL || pw->window == NULL)
        return;

    GetAttr(MUIA_Window_Open, pw->window, &open);
    if (open)
    {
        DoMethod(pw->window, MUIM_Window_ToFront);
        set(pw->window, MUIA_Window_Activate, TRUE);
    }
}

enum AvibePrefsResult AvibePrefsHandle(struct AvibePrefsWindow *pw,
                                       LONG returnID)
{
    struct AvibePrefs prefs;
    ULONG page = 0;

    switch (returnID)
    {
        case AVIBE_ID_PREFS_APPLY:
        case AVIBE_ID_PREFS_SAVE:
            AvibePrefsGeneralFromControls(&pw->generalControls, &AvibeGeneral);
            AvibePrefsSyntaxFromControls(&pw->syntaxControls, &AvibeGeneral);
            AvibePrefsDevFromControls(&pw->devControls, &AvibeGeneral);
            AvibePrefsFromControls(&pw->editorControls, &pw->prefs);
            AvibePrefsFromControls(&pw->shellControls, &pw->shellPrefs);
            AvibePrefsToEditor(&pw->prefs, &AvibeCurrentEditorSettings);
            AvibePrefsToEditor(&pw->shellPrefs, &AvibeCurrentShellSettings);
            if (returnID == AVIBE_ID_PREFS_SAVE &&
                !AvibePrefsSave(&pw->prefs, &pw->shellPrefs))
            {
                char text[256];

                snprintf(text, sizeof(text),
                         MSG(MSG_THE_SETTINGS_COULD_NOT_BE), AVIBE_PREFS_FILE);
                AvibeUiShowMessage(pw->app, pw->window, MSG(MSG_SAVE), text);
            }
            return AVIBE_PREFS_APPLY;

        case AVIBE_ID_PREFS_RESET:
            /*
             * Nur die Bedienelemente der gerade sichtbaren Seite; erst
             * "Anwenden" uebernimmt die Werte.
             */
            AvibePrefsDefaults(&prefs);
            GetAttr(MUIA_Group_ActivePage, pw->pages, &page);
            if (page == AVIBE_PREFS_PAGE_GENERAL)
            {
                struct AvibeGeneralPrefs general;

                AvibePrefsGeneralDefaults(&general);
                AvibePrefsGeneralToControls(&pw->generalControls, &general);
            }
            else if (page == AVIBE_PREFS_PAGE_EDITOR)
                AvibePrefsToControls(&pw->editorControls, &prefs);
            else if (page == AVIBE_PREFS_PAGE_SHELL)
                AvibePrefsToControls(&pw->shellControls, &prefs);
            else if (page == AVIBE_PREFS_PAGE_SYNTAX)
            {
                struct AvibeGeneralPrefs general;

                memset(&general, 0, sizeof(general));
                AvibePrefsSyntaxDefaults(&general);
                AvibePrefsSyntaxToControls(&pw->syntaxControls, &general);
            }
            else if (page == AVIBE_PREFS_PAGE_DEVELOPMENT)
            {
                /* Standard: kein Projekt (erst "Anwenden" schliesst es). */
                set(pw->devControls.projectString, MUIA_String_Contents, "");
                set(pw->devControls.nameString, MUIA_String_Contents, "");
                set(pw->devControls.makeString, MUIA_String_Contents, "");
                set(pw->devControls.projCompilerString, MUIA_String_Contents,
                    "");
                set(pw->devControls.projFlagsString, MUIA_String_Contents, "");
                set(pw->devControls.compilerString, MUIA_String_Contents,
                    AVIBE_TC_DEFAULT_COMPILER);
                set(pw->devControls.flagsString, MUIA_String_Contents,
                    AVIBE_TC_DEFAULT_FLAGS);
                set(pw->devControls.incString, MUIA_String_Contents, "");
                set(pw->devControls.libString, MUIA_String_Contents, "");
            }
            return AVIBE_PREFS_DONE;

        case AVIBE_ID_PREFS_DETECT:
            AvibePrefsDetectSdk(&pw->devControls);
            return AVIBE_PREFS_DONE;

        case AVIBE_ID_PREFS_FONT:
            AvibePrefsChooseFont(pw, &pw->editorControls);
            return AVIBE_PREFS_DONE;

        case AVIBE_ID_PREFS_SHELLFONT:
            AvibePrefsChooseFont(pw, &pw->shellControls);
            return AVIBE_PREFS_DONE;

        case AVIBE_ID_PREFS_CLOSE:
            set(pw->window, MUIA_Window_Open, FALSE);
            return AVIBE_PREFS_DONE;

        default:
            return AVIBE_PREFS_NOT_MINE;
    }
}
