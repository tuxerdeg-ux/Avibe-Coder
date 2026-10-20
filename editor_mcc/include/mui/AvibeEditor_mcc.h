/***************************************************************************

 AvibeEditor.mcc - Avibe Coder editor class (modified TextEditor.mcc)

 Based on TextEditor.mcc, Copyright (C) 1997-2000 Allan Odgaard and
 Copyright (C) 2005-2021 TextEditor.mcc Open Source Team, licensed under the
 GNU Lesser General Public License, version 2.1 or later. This is a MODIFIED
 version; see AVIBE-CHANGES.md in the parent directory.

 The class is API compatible with TextEditor.mcc (all MUIA_TextEditor_* and
 MUIM_TextEditor_* identifiers keep their values) and adds the attributes
 below. Only the class name differs.

***************************************************************************/

#ifndef MUI_AVIBEEDITOR_MCC_H
#define MUI_AVIBEEDITOR_MCC_H

#include <mui/TextEditor_mcc.h>

#define MUIC_AvibeEditor    "AvibeEditor.mcc"

#if defined(__AROS__) && !defined(NO_INLINE_STDARG)
#define AvibeEditorObject   MUIOBJMACRO_START(MUIC_AvibeEditor)
#else
#define AvibeEditorObject   MUI_NewObject(MUIC_AvibeEditor
#endif

/*
 * MUIA_AvibeEditor_LineNumbers -- [ISG], BOOL
 *   Shows a line number gutter at the left edge of the text area. The gutter
 *   is part of the object (inner left margin), is drawn together with the
 *   text and follows scrolling and editing automatically. Only supported with
 *   MUIV_TextEditor_WrapMode_NoWrap. Defaults to FALSE.
 *
 * MUIA_AvibeEditor_LineNumberDigits -- [ISG], ULONG
 *   Minimum number of digits the gutter is dimensioned for. The gutter is
 *   widened automatically whenever the line count needs more digits (when
 *   the object is shown, when the gutter is toggled and while typing).
 *   Defaults to 4.
 *
 * MUIA_AvibeEditor_ShowWhitespace -- [ISG], BOOL
 *   Makes whitespace visible: every space is marked with a small dot, every
 *   TAB character with a small arrow. Only the display changes, the text is
 *   not touched. Use together with MUIA_TextEditor_ConvertTabs = FALSE to
 *   keep real TAB characters in the text. Defaults to FALSE.
 *
 * MUIA_AvibeEditor_Folding -- [ISG], BOOL
 *   Enables code folding. A fold symbol column is added to the gutter; a
 *   click on the symbol collapses or expands a block (curly braces
 *   "{ ... }" or "region" / "endregion" comment markers). Collapsed blocks
 *   show only their first line followed by "...". The text is never
 *   changed. Editing text next to a collapsed block expands the folds.
 *   Only supported with MUIV_TextEditor_WrapMode_NoWrap. Defaults to FALSE.
 *
 * MUIA_AvibeEditor_FoldedBlocks -- [..G], ULONG
 *   Number of currently collapsed blocks.
 */
#define MUIA_AvibeEditor_LineNumbers       (TextEditor_Dummy + 0x60)
#define MUIA_AvibeEditor_LineNumberDigits  (TextEditor_Dummy + 0x61)
#define MUIA_AvibeEditor_ShowWhitespace    (TextEditor_Dummy + 0x62)
#define MUIA_AvibeEditor_Folding           (TextEditor_Dummy + 0x63)
#define MUIA_AvibeEditor_FoldedBlocks      (TextEditor_Dummy + 0x64)

/*
 * MUIA_AvibeEditor_Settings -- [IS.], const struct AvibeEditorSettings *
 *   Settings of this editor object (tab width, font, colors, cursor). The
 *   structure is copied; set only those fields whose AVIBE_EDSET_#? bit is
 *   present in "flags", all others keep the built-in defaults. The MCC reads
 *   the values when it is set up (window opened), so after changing them at
 *   run time close and reopen the window.
 *   A NULL pointer removes all overrides.
 *
 *   tabSize      2..12            (default 4)
 *   cursorWidth  1..6             (default 6)
 *   blinkSpeed   0 = off, 1..20   (default off), one step = 25 ms
 *   fixedFont    "name/size"      e.g. "topaz/8"; empty = system fixed font
 *   textColor, backgroundColor, markedColor
 *                MUI pen specs as delivered by Poppen.mui
 *                (MUIA_Pendisplay_Spec), e.g. "m5" or "rRRRRRRRR,GGGGGGGG,BBBBBBBB"
 */
#define AVIBE_EDSET_TABSIZE      0x0001UL
#define AVIBE_EDSET_CURSORWIDTH  0x0002UL
#define AVIBE_EDSET_BLINKSPEED   0x0004UL
#define AVIBE_EDSET_FONT         0x0008UL
#define AVIBE_EDSET_TEXTCOLOR    0x0010UL
#define AVIBE_EDSET_BACKGROUND   0x0020UL
#define AVIBE_EDSET_MARKEDCOLOR  0x0040UL

struct AvibeEditorSettings
{
    ULONG flags;                /* AVIBE_EDSET_#? */
    ULONG tabSize;
    ULONG cursorWidth;
    ULONG blinkSpeed;
    char fixedFont[64];
    char textColor[32];
    char backgroundColor[32];
    char markedColor[32];
};

#define MUIA_AvibeEditor_Settings          (TextEditor_Dummy + 0x65)

/*
 * MUIM_AvibeEditor_FoldAll -- collapse all foldable blocks of the outermost
 *   level (markers, braces, indentation). Needs MUIA_AvibeEditor_Folding.
 * MUIM_AvibeEditor_UnfoldAll -- expand all collapsed blocks.
 * Both methods take no parameters.
 */
#define MUIM_AvibeEditor_FoldAll           (TextEditor_Dummy + 0x70)
#define MUIM_AvibeEditor_UnfoldAll         (TextEditor_Dummy + 0x71)

#endif /* MUI_AVIBEEDITOR_MCC_H */
