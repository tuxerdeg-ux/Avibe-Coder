#define __USE_INLINE__

#include <exec/types.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>
#include <mui/TextEditor_mcc.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>

#include <SDI_hook.h>

#include "avibe_editor.h"

static struct MUI_CustomClass *AvibeTextEditorClass = NULL;
static ULONG AvibeLineNumberCount = 1;

DISPATCHER(AvibeTextEditorDispatcher)
{
    return IDoSuperMethodA(cl, obj, msg);
}

BOOL AvibeEditorInit(void)
{
    if (AvibeTextEditorClass != NULL)
        return TRUE;

    AvibeTextEditorClass = MUI_CreateCustomClass(
        NULL, MUIC_TextEditor, NULL, 0, ENTRY(AvibeTextEditorDispatcher));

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

/* MCC-Editor wie im TextEditor-Demo direkt neben seiner Scrollleiste anordnen. */
Object *AvibeEditorCreate(Object **editorOut, Object **lineNumbersOut)
{
    Object *verticalSlider;
    Object *lineNumbers;
    Object *editor;
    Object *editorLayout;

    if (editorOut != NULL)
        *editorOut = NULL;
    if (lineNumbersOut != NULL)
        *lineNumbersOut = NULL;

    if (AvibeTextEditorClass == NULL)
        return NULL;

    lineNumbers = NewObject(AvibeTextEditorClass->mcc_Class, NULL,
        MUIA_TextEditor_Contents, "1",
        MUIA_TextEditor_FixedFont, TRUE,
        MUIA_TextEditor_ReadOnly, TRUE,
        MUIA_TextEditor_Columns, 5,
        MUIA_TextEditor_WrapMode, MUIV_TextEditor_WrapMode_NoWrap,
        MUIA_ShowMe, FALSE,
        MUIA_Weight, 0,
        TAG_DONE);
    if (lineNumbers == NULL)
        return NULL;

    verticalSlider = ScrollbarObject,
        MUIA_Prop_Horiz, FALSE,
        MUIA_HorizWeight, 0,
        MUIA_VertWeight, 100,
    End;
    if (verticalSlider == NULL)
    {
        MUI_DisposeObject(lineNumbers);
        return NULL;
    }

    editor = NewObject(AvibeTextEditorClass->mcc_Class, NULL,
        MUIA_TextEditor_Contents, "",
        MUIA_TextEditor_FixedFont, TRUE,
        MUIA_TextEditor_ImportHook, MUIV_TextEditor_ImportHook_Plain,
        MUIA_TextEditor_ExportHook, MUIV_TextEditor_ExportHook_Plain,
        MUIA_TextEditor_WrapMode, MUIV_TextEditor_WrapMode_NoWrap,
        MUIA_TextEditor_Slider, verticalSlider,
        MUIA_Weight, 100,
        TAG_DONE);
    if (editor == NULL)
    {
        MUI_DisposeObject(verticalSlider);
        MUI_DisposeObject(lineNumbers);
        return NULL;
    }

    editorLayout = HGroup,
        MUIA_Group_Spacing, 0,
        Child, lineNumbers,
        Child, editor,
        Child, verticalSlider,
        MUIA_Weight, 100,
    End;
    if (editorLayout == NULL)
        return NULL;

    if (editorOut != NULL)
        *editorOut = editor;
    if (lineNumbersOut != NULL)
        *lineNumbersOut = lineNumbers;

    return editorLayout;
}

static ULONG AvibeAppendNumber(STRPTR buffer, ULONG offset, ULONG value)
{
    char digits[10];
    ULONG count = 0;

    do
    {
        digits[count++] = (char)('0' + value % 10);
        value /= 10;
    } while (value != 0 && count < sizeof(digits));

    while (count != 0)
        buffer[offset++] = digits[--count];

    return offset;
}

static BOOL AvibeEditorRenderVisibleLineNumbers(Object *editor,
                                                Object *lineNumbers)
{
    ULONG firstLine = 0;
    ULONG firstOffset = 0;
    ULONG lineHeight = 0;
    ULONG visibleLines = 0;
    ULONG remainingLines;
    ULONG digits = 1;
    ULONG value;
    ULONG allocationSize;
    ULONG offset = 0;
    ULONG line;
    STRPTR contents;

    if (editor == NULL || lineNumbers == NULL)
        return FALSE;

    if (AvibeLineNumberCount == 0)
        return FALSE;

    /* Keep the gutter MCC proportional to the viewport, not document size. */
    get(editor, MUIA_TextEditor_Prop_First, &firstOffset);
    get(editor, MUIA_TextEditor_Prop_DeltaFactor, &lineHeight);
    get(editor, MUIA_TextEditor_Prop_Visible, &visibleLines);
    if (visibleLines == 0 || lineHeight == 0)
        return TRUE;

    firstLine = firstOffset / lineHeight;
    if (firstLine >= AvibeLineNumberCount)
        firstLine = AvibeLineNumberCount - 1;

    remainingLines = AvibeLineNumberCount - firstLine;
    if (visibleLines > remainingLines)
        visibleLines = remainingLines;

    for (value = AvibeLineNumberCount; value >= 10; value /= 10)
        digits++;

    if (visibleLines > (~0UL - 1) / (digits + 1))
        return FALSE;

    allocationSize = visibleLines * (digits + 1);
    contents = (STRPTR)AllocVecTags(allocationSize, AVT_Type, MEMF_PRIVATE,
                                    AVT_Lock, FALSE, TAG_DONE);
    if (contents == NULL)
        return FALSE;

    for (line = 0; line < visibleLines; line++)
    {
        offset = AvibeAppendNumber(contents, offset, firstLine + line + 1);
        if (line + 1 < visibleLines)
            contents[offset++] = '\n';
    }
    contents[offset] = '\0';

    set(lineNumbers, MUIA_TextEditor_Contents, contents);
    set(lineNumbers, MUIA_TextEditor_HasChanged, FALSE);
    FreeVec(contents);
    return TRUE;
}

BOOL AvibeEditorUpdateLineNumbers(Object *editor, Object *lineNumbers)
{
    if (editor == NULL || lineNumbers == NULL)
        return FALSE;

    return AvibeEditorRenderVisibleLineNumbers(editor, lineNumbers);
}

BOOL AvibeEditorScrollLineNumbers(Object *editor, Object *lineNumbers)
{
    return AvibeEditorRenderVisibleLineNumbers(editor, lineNumbers);
}

BOOL AvibeEditorRefreshLineCount(Object *editor)
{
    STRPTR text;
    STRPTR current;
    ULONG lineCount = 1;

    text = AvibeEditorExportText(editor);
    if (text == NULL)
        return FALSE;

    for (current = text; *current != '\0'; current++)
    {
        if (*current == '\n')
            lineCount++;
    }

    FreeVec(text);
    AvibeLineNumberCount = lineCount;
    return TRUE;
}

/* Exportiert einen eigenen, vom Aufrufer freizugebenden Textpuffer. */
STRPTR AvibeEditorExportText(Object *editor)
{
    if (editor == NULL)
        return NULL;

    return (STRPTR)DoMethod(editor, MUIM_TextEditor_ExportText);
}

/* Ersetzt den gesamten Dokumenttext. */
BOOL AvibeEditorSetText(Object *editor, CONST_STRPTR text)
{
    CONST_STRPTR current;
    ULONG lineCount = 1;

    if (editor == NULL)
        return FALSE;

    if (text == NULL)
        text = "";

    for (current = text; *current != '\0'; current++)
    {
        if (*current == '\n')
            lineCount++;
    }

    set(editor, MUIA_TextEditor_Contents, text);
    set(editor, MUIA_TextEditor_HasChanged, FALSE);
    AvibeLineNumberCount = lineCount;
    return TRUE;
}

void AvibeEditorMarkSaved(Object *editor)
{
    if (editor != NULL)
        set(editor, MUIA_TextEditor_HasChanged, FALSE);
}

/* Cursorposition als Zeichenoffset abfragen. */
ULONG AvibeEditorGetCursorPos(Object *editor)
{
    ULONG position = 0;

    if (editor != NULL)
        get(editor, MUIA_TextEditor_CursorIndex, &position);

    return position;
}

/* Zeilenanzahl durch Export des reinen Textinhalts ermitteln. */
ULONG AvibeEditorGetLineCount(Object *editor)
{
    STRPTR text;
    STRPTR current;
    ULONG lines = 0;

    text = AvibeEditorExportText(editor);
    if (text == NULL)
        return 0;

    lines = 1;
    for (current = text; *current != '\0'; current++)
    {
        if (*current == '\n')
            lines++;
    }

    FreeVec(text);
    return lines;
}

/* Abfragen, ob der Editor Aenderungen meldet. */
BOOL AvibeEditorIsChanged(Object *editor)
{
    BOOL changed = FALSE;

    if (editor != NULL)
        get(editor, MUIA_TextEditor_HasChanged, &changed);

    return changed;
}
