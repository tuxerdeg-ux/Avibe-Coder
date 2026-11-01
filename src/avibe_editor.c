#define __USE_INLINE__

#include <exec/types.h>
#include <exec/memory.h>
#include <string.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>
#include <mui/TextEditor_mcc.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <SDI_hook.h>

#include "avibe_editor.h"
#include "avibe_log.h"
#include "avibe_prefs.h"

static struct MUI_CustomClass *AvibeTextEditorClass = NULL;

/*
 * Effizienter Plain-Text-Export-Hook.
 *
 * Hintergrund: Der in TextEditor.mcc eingebaute Export-Hook (ExportHook.c)
 * vergroessert seinen Sammelpuffer pro Zeile nur um wenige Bytes und kopiert
 * dabei per memcpy den GESAMTEN bisherigen Puffer um. Bei sehr vielen Zeilen
 * (100.000+) ist das quadratisch (O(n^2)): Der Aufruf MUIM_TextEditor_ExportText
 * scheint dann zu "haengen". MUIA_TextEditor_ExportHook akzeptiert laut
 * GetSetAttrs.c (default-Zweig) aber einen eigenen Hook. Dieser Hook sammelt den
 * reinen Text mit geometrischem Pufferwachstum (Verdopplung) und ist damit O(n).
 *
 * Der Hook wird pro Zeile mit einem ExportMessage aufgerufen (CallHookPkt mit
 * NULL als Objekt). UserData traegt unseren Pufferzustand zwischen den Aufrufen.
 * emsg->Contents enthaelt die Zeile, emsg->Length deren Laenge inkl. '\n'; beim
 * letzten Zeilenaufruf hat der MCC das abschliessende '\n' bereits abgezogen.
 */
struct AvibeExportBuffer
{
    STRPTR data;      /* gesammelter Text (NUL-terminiert nach letzter Zeile) */
    ULONG size;       /* allozierte Groesse von data */
    ULONG used;       /* belegte Bytes in data */
    ULONG count;      /* Anzahl bislang verarbeiteter Zeilen (DEV-Diagnose) */
    BOOL failed;      /* Allokationsfehler waehrend des Exports */
};

/*
 * Kompatible Nachbildung der (privaten) ExportMessage des MCC. Damit die
 * Offsets exakt uebereinstimmen, wird dieselbe 2-Byte-Packung verwendet, die
 * auch der oeffentliche Header (mui/TextEditor_mcc.h) fuer PPC/GNUC setzt.
 * Die privaten Styles/Colors-Felder sind fuer den reinen Text-Export
 * unerheblich und werden als undurchsichtige Zeiger (APTR) nachgebildet.
 * Verifizierte Offsets: UserData=0, Contents=4, Length=8, Last=38,
 * failure=44, sizeof=46.
 */
#pragma pack(2)
struct AvibeExportMessage
{
    APTR UserData;
    CONST_STRPTR Contents;
    ULONG Length;
    ULONG SkipFront;   /* ungenutzt beim Ganztextexport */
    ULONG SkipBack;    /* ungenutzt beim Ganztextexport */
    APTR Styles;       /* privat im MCC, hier nicht ausgewertet */
    APTR Colors;       /* privat im MCC, hier nicht ausgewertet */
    BOOL Highlight;
    UWORD Flow;
    UWORD Separator;
    LONG ExportWrap;
    BOOL Last;
    APTR data;
    BOOL failure;
};
#pragma pack()

#define AVIBE_EXPORT_INITIAL_SIZE 8192UL

/*
 * AllocVec/FreeVec sind in der OS4-Exec als DEPRECATED markiert, bleiben aber
 * die Hooks kompatiblen Allokatoren (der MCC gibt den Puffer per FreeVec
 * frei). Die Warnungen werden deshalb lokal unterdrueckt.
 */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"

HOOKPROTONHNO(AvibeExportTextHook, STRPTR, struct AvibeExportMessage *emsg)
{
    struct AvibeExportBuffer *buf = (struct AvibeExportBuffer *)emsg->UserData;
    ULONG length;
    ULONG needed;

    /* Erster Aufruf: Pufferzustand anlegen. */
    if (buf == NULL)
    {
        buf = (struct AvibeExportBuffer *)AllocVec(sizeof(*buf), MEMF_ANY);
        if (buf == NULL)
            return NULL;

        buf->data = (STRPTR)AllocVec(AVIBE_EXPORT_INITIAL_SIZE, MEMF_ANY);
        if (buf->data == NULL)
        {
            FreeVec(buf);
            return NULL;
        }
        buf->size = AVIBE_EXPORT_INITIAL_SIZE;
        buf->used = 0;
        buf->count = 0;
        buf->failed = FALSE;
    }

    buf->count++;
#ifdef AVIBE_DEV
    /* Fortschritt protokollieren: belegt, dass der Hook laeuft und wie weit. */
    if (buf->count == 1 || (buf->count % 20000) == 0)
        AvibeLogEvent("EXPORT-HOOK: Zeile verarbeitet", buf->count);
    if (buf->count == 1)
    {
        /* Diagnose: gemeldete Laenge der ersten Zeile (sollte 60 sein). */
        AvibeLogEvent("EXPORT-HOOK: gemeldete Laenge Zeile 1", emsg->Length);
        AvibeLogEvent("EXPORT-HOOK: Last-Flag Zeile 1", (ULONG)emsg->Last);
    }
#endif

    /*
     * Die Laenge NICHT blind aus emsg->Length uebernehmen: Ein falscher
     * Struktur-Offset (Packung) wuerde hier Muell liefern und dazu fuehren,
     * dass (fast) nichts kopiert wird. Stattdessen die Zeilenlaenge robust
     * selbst bestimmen: Contents zeigt auf gueltigen, NUL-terminierten Text.
     * So sind wir voellig unabhaengig vom emsg->Length-Offset.
     */
    length = 0;
    while (emsg->Contents[length] != '\0' &&
           emsg->Contents[length] != '\n')
    {
        length++;
    }
    /* Zeilenumbruch der Zeile mituebernehmen, sofern vorhanden. */
    if (emsg->Contents[length] == '\n')
        length++;

    /* Platz fuer diese Zeile inkl. abschliessendem NUL sicherstellen. */
    needed = buf->used + length + 1;
    if (needed > buf->size)
    {
        ULONG newSize = buf->size;
        STRPTR newData;

        /* Geometrisch wachsen (Verdopplung) statt klein linear. */
        while (newSize < needed)
            newSize *= 2;

        newData = (STRPTR)AllocVec(newSize, MEMF_ANY);
        if (newData == NULL)
        {
            buf->failed = TRUE;
            return NULL;
        }
        CopyMem(buf->data, newData, buf->used);
        FreeVec(buf->data);
        buf->data = newData;
        buf->size = newSize;
    }

    /* Zeile anhaengen (Laenge inkl. '\n', beim letzten Zeilenaufruf ohne). */
    CopyMem((APTR)emsg->Contents, buf->data + buf->used, length);
    buf->used += length;

    /*
     * IMMER den State (buf) zurueckgeben, NICHT den Textpuffer. Der Offset
     * von emsg->Last ist nicht zuverlaessig (private MCC-Struktur): Wuerde der
     * Hook den Textpuffer zum falsch ermittelten Zeitpunkt zurueckgeben, gaebe
     * es Datenverlust (genau der 3-Byte-Bug). Die Finalisierung - NUL-Terminator
     * setzen und den Textpuffer aus dem State herausloesen - erledigt deshalb
     * AvibeEditorExportText nach dem Durchlauf ueber alle Zeilen.
     */
    return (STRPTR)buf;
}
MakeHook(AvibeExportTextHookStatic, AvibeExportTextHook);

#pragma GCC diagnostic pop

DISPATCHER(AvibeTextEditorDispatcher)
{
    return IDoSuperMethodA(cl, obj, msg);
}

BOOL AvibeEditorInit(void)
{
    if (AvibeTextEditorClass != NULL)
        return TRUE;

    AvibeTextEditorClass = MUI_CreateCustomClass(
        NULL, MUIC_AvibeEditor, NULL, 0, ENTRY(AvibeTextEditorDispatcher));

    return AvibeTextEditorClass != NULL;
}

BOOL AvibeEditorShutdown(void)
{
    if (AvibeTextEditorClass == NULL)
        return TRUE;

    if (!MUI_DeleteCustomClass(AvibeTextEditorClass))
        return FALSE;

    AvibeTextEditorClass = NULL;
    return TRUE;
}

/*
 * Editor mit eingebautem Zeilennummernrand (AvibeEditor.mcc) direkt neben seiner
 * Scrollleiste anordnen. Der Rand ist Teil des Editors und wird mit
 * AvibeEditorSetLineNumbers() ein- und ausgeschaltet.
 */
Object *AvibeEditorCreate(Object **editorOut)
{
    Object *verticalSlider;
    Object *horizontalSlider;
    Object *editor;
    Object *textRow;
    Object *editorLayout;

    if (editorOut != NULL)
        *editorOut = NULL;

    if (AvibeTextEditorClass == NULL)
        return NULL;

    verticalSlider = ScrollbarObject,
        MUIA_Prop_Horiz, FALSE,
        MUIA_HorizWeight, 0,
        MUIA_VertWeight, 100,
    End;
    if (verticalSlider == NULL)
        return NULL;

    /* Waagerechte Leiste fuer Zeilen, die breiter sind als der Editor (kein
       Umbruch; der Editor schaltet sie bei Bedarf frei). */
    horizontalSlider = ScrollbarObject,
        MUIA_Group_Horiz, TRUE,     /* Scrollbar.mui wird damit waagerecht */
        MUIA_Prop_Horiz, TRUE,
        MUIA_HorizWeight, 100,
        MUIA_VertWeight, 0,
    End;
    if (horizontalSlider == NULL)
    {
        MUI_DisposeObject(verticalSlider);
        return NULL;
    }

    editor = NewObject(AvibeTextEditorClass->mcc_Class, NULL,
        MUIA_TextEditor_Contents, "",
        MUIA_TextEditor_FixedFont, TRUE,
        MUIA_TextEditor_ImportHook, MUIV_TextEditor_ImportHook_Plain,
        MUIA_TextEditor_ExportHook, &AvibeExportTextHookStatic,
        MUIA_TextEditor_WrapMode, MUIV_TextEditor_WrapMode_NoWrap,
        MUIA_TextEditor_Slider, verticalSlider,
        MUIA_TextEditor_HorizontalSlider, horizontalSlider,
        /* Tabs im Text erhalten statt in Leerzeichen umzuwandeln. */
        MUIA_TextEditor_ConvertTabs, FALSE,
        MUIA_AvibeEditor_LineNumbers, FALSE,
        MUIA_AvibeEditor_ShowWhitespace, FALSE,
        MUIA_AvibeEditor_AutoIndent, TRUE,
        MUIA_AvibeEditor_Folding,
            AvibePrefsGeneral()->startFolding != 0 ? TRUE : FALSE,
        MUIA_AvibeEditor_Settings, (ULONG)AvibePrefsEditorSettings(),
        MUIA_Weight, 100,
        TAG_DONE);
    if (editor == NULL)
    {
        MUI_DisposeObject(horizontalSlider);
        MUI_DisposeObject(verticalSlider);
        return NULL;
    }

    textRow = HGroup,
        MUIA_Group_Spacing, 0,
        Child, editor,
        Child, verticalSlider,
        MUIA_Weight, 100,
    End;
    if (textRow == NULL)
    {
        MUI_DisposeObject(editor);
        MUI_DisposeObject(horizontalSlider);
        MUI_DisposeObject(verticalSlider);
        return NULL;
    }

    editorLayout = VGroup,
        MUIA_Group_Spacing, 0,
        Child, textRow,
        Child, horizontalSlider,
        MUIA_Weight, 100,
    End;
    if (editorLayout == NULL)
    {
        MUI_DisposeObject(textRow);
        return NULL;
    }

    if (editorOut != NULL)
        *editorOut = editor;

    return editorLayout;
}

/* Zeilennummernrand des Editors ein- oder ausschalten. */
void AvibeEditorSetLineNumbers(Object *editor, BOOL show)
{
    if (editor != NULL)
        set(editor, MUIA_AvibeEditor_LineNumbers, show ? TRUE : FALSE);
}

/* Leerzeichen (Punkte) und Tabs (Pfeile) sichtbar machen oder ausblenden. */
void AvibeEditorSetShowWhitespace(Object *editor, BOOL show)
{
    if (editor != NULL)
        set(editor, MUIA_AvibeEditor_ShowWhitespace, show ? TRUE : FALSE);
}

/* Code-Folding (Faltsymbole im Rand, Bloecke ein-/ausklappen) ein- oder ausschalten. */
void AvibeEditorSetFolding(Object *editor, BOOL enable)
{
    if (editor != NULL)
        set(editor, MUIA_AvibeEditor_Folding, enable ? TRUE : FALSE);
}

/* Alle Bloecke einklappen. */
void AvibeEditorFoldAll(Object *editor)
{
    if (editor != NULL)
        DoMethod(editor, MUIM_AvibeEditor_FoldAll);
}

/* Alle eingeklappten Bloecke wieder aufklappen. */
void AvibeEditorUnfoldAll(Object *editor)
{
    if (editor != NULL)
        DoMethod(editor, MUIM_AvibeEditor_UnfoldAll);
}

/* Abfragen, ob der Zeilennummernrand eingeschaltet ist. */
BOOL AvibeEditorGetLineNumbers(Object *editor)
{
    /* get() schreibt 32 Bit; BOOL ist unter AmigaOS 4 nur 16 Bit breit. */
    ULONG shown = FALSE;

    if (editor != NULL)
        get(editor, MUIA_AvibeEditor_LineNumbers, &shown);

    return shown != FALSE;
}

/* Exportiert einen eigenen, vom Aufrufer freizugebenden Textpuffer. */
STRPTR AvibeEditorExportText(Object *editor)
{
    STRPTR text;

    if (editor == NULL)
        return NULL;

#ifdef AVIBE_DEV
    /*
     * Diagnose vor dem eigentlichen Export: Zeilenanzahl (ohne Export, via
     * Prop_Entries) und freier RAM. Das frueher hier verwendete StackSwap auf
     * einen doppelten Stack half nicht und wurde entfernt - der eigene
     * O(n)-Export-Hook (siehe oben) loest das eigentliche Problem.
     */
    {
        ULONG entries = 0;
        ULONG freeMem = 0;
        ULONG largestMem = 0;

        get(editor, MUIA_TextEditor_Prop_Entries, &entries);
        freeMem = AvailMem(MEMF_ANY);
        largestMem = AvailMem(MEMF_ANY | MEMF_LARGEST);
        AvibeLogEvent("EXPORT: Zeilen im Editor", entries);
        AvibeLogEvent("EXPORT: freier RAM (Bytes)", freeMem);
        AvibeLogEvent("EXPORT: groesster freier Block (Bytes)", largestMem);
    }
    AVIBE_LOG("EXPORT: MUIM_TextEditor_ExportText wird aufgerufen\n");
#endif

    text = (STRPTR)DoMethod(editor, MUIM_TextEditor_ExportText);

#ifdef AVIBE_DEV
    if (text == NULL)
        AVIBE_LOG("EXPORT: FEHLER Aufruf lieferte NULL\n");
#endif

    /*
     * Der eigene Hook gibt durchgehend den State (struct AvibeExportBuffer *)
     * zurueck, nie vorab den Textpuffer. Hier den State finalisieren:
     * NUL-Terminator setzen, den Textpuffer herausloesen und den State freigeben.
     * So ist das Ergebnis unabhaengig von jedem emsg->Last-Offset-Fehler.
     */
    if (text != NULL)
    {
        struct AvibeExportBuffer *state = (struct AvibeExportBuffer *)text;

        if (state->failed)
        {
            /* Allokationsfehler waehrend des Exports: aufraeumen, Fehler melden. */
            FreeVec(state->data);
            FreeVec(state);
#ifdef AVIBE_DEV
            AVIBE_LOG("EXPORT: FEHLER Hook meldet Allokationsfehler\n");
#endif
            return NULL;
        }

        state->data[state->used] = '\0';
        text = state->data;
        FreeVec(state);
    }

#ifdef AVIBE_DEV
    if (text != NULL)
    {
        AvibeLogEvent("EXPORT: Textlaenge (Bytes)", (ULONG)strlen(text));
        AVIBE_LOG("EXPORT: Aufruf zurueckgekehrt, Puffer erhalten\n");
    }
#endif

    return text;
}

/* Ersetzt den gesamten Dokumenttext. */
BOOL AvibeEditorSetText(Object *editor, CONST_STRPTR text)
{
    if (editor == NULL)
        return FALSE;

    if (text == NULL)
        text = "";

    set(editor, MUIA_TextEditor_Contents, text);
    set(editor, MUIA_TextEditor_HasChanged, FALSE);
    return TRUE;
}

void AvibeEditorMarkSaved(Object *editor)
{
    if (editor != NULL)
        set(editor, MUIA_TextEditor_HasChanged, FALSE);
}

/* Abfragen, ob der Editor Aenderungen meldet. */
BOOL AvibeEditorIsChanged(Object *editor)
{
    /* get() schreibt 32 Bit; BOOL ist unter AmigaOS 4 nur 16 Bit breit. */
    ULONG changed = FALSE;

    if (editor != NULL)
        get(editor, MUIA_TextEditor_HasChanged, &changed);

    return changed != FALSE;
}
