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

/*
 * Syntax colouring. The application supplies a hook that splits a line into
 * coloured ranges (the tokenizer lives in avibe.library); the editor walks
 * over all lines and stores the colours with the lines. The colours are only
 * a display layer: they are not part of the undo buffer, do not set
 * MUIA_TextEditor_HasChanged and are never written by the export hooks.
 *
 * MUIA_AvibeEditor_SyntaxHook -- [IS.], struct Hook *
 *   Called once per line, in order, from MUIM_AvibeEditor_Colorize as
 *   hook(hook, editor, struct AvibeSyntaxMsg *). The hook fills in
 *   tokens/count and returns the state for the next line (see
 *   avibe_highlight.h; the first line of the text gets state 0).
 *   NULL removes the hook and all colours at the next Colorize.
 *
 * MUIA_AvibeEditor_SyntaxColors -- [IS.], const ULONG *
 *   Table with AVIBE_SYN_TYPES entries, indexed by token type. An entry is
 *   AVIBE_SYN_RGB(0xRRGGBB) or 0 for "normal text colour". The table is
 *   copied.
 *
 * MUIM_AvibeEditor_Colorize -- (re)colour all lines. Result: TRUE if any
 *   colour has changed (the visible lines are redrawn then).
 */
#define AVIBE_SYN_TYPES        16
#define AVIBE_SYN_MAXTOKENS    256
#define AVIBE_SYN_RGB(rgb)     (0x01000000UL | ((rgb) & 0x00FFFFFFUL))

struct AvibeSyntaxToken
{
    ULONG start;     /* byte offset in the line */
    ULONG length;
    ULONG type;      /* index into the colour table */
};

struct AvibeSyntaxMsg
{
    CONST_STRPTR text;               /* line without line break */
    ULONG length;
    ULONG state;                     /* state at the start of the line */
    struct AvibeSyntaxToken *tokens; /* buffer for the hook */
    ULONG maxTokens;
    ULONG count;                     /* hook: number of tokens delivered */
};

#define MUIA_AvibeEditor_SyntaxHook        (TextEditor_Dummy + 0x66)
#define MUIA_AvibeEditor_SyntaxColors      (TextEditor_Dummy + 0x67)
#define MUIM_AvibeEditor_Colorize          (TextEditor_Dummy + 0x72)

/*
 * MUIA_AvibeEditor_AutoIndent -- [ISG], BOOL
 *   A new line created with Return starts with the leading whitespace of the
 *   previous line. Defaults to FALSE.
 *
 * Key requests: some keys are not processed by the editor but reported to the
 *   application with MUIM_Application_ReturnID (ID = AVIBE_KEYREQ_FIRST + n):
 *     +0 F3, +1 Shift-F3, +2 Ctrl-G, +3 Tab with a block over several lines,
 *     +4 Shift-Tab, +5 Ctrl-Space. Not sent in read-only mode.
 *
 * MUIM_AvibeEditor_MatchBracket -- find the bracket belonging to the one at
 *   or directly before the cursor ( ) [ ] { }. Parameters: ULONG flags,
 *   LONG *x, LONG *y (0-based position of the partner, may be NULL).
 *   Result: TRUE if a partner was found. With AVIBE_MATCH_MARK both
 *   brackets are framed in the text (otherwise a frame set earlier is
 *   removed); the frame disappears with the next call without the flag.
 *
 * MUIM_AvibeEditor_UndoGroup -- ULONG begin. All undo steps stored between a
 *   call with TRUE and one with FALSE are undone and redone with a single
 *   Undo/Redo.
 */
#define MUIA_AvibeEditor_AutoIndent        (TextEditor_Dummy + 0x68)
#define MUIM_AvibeEditor_MatchBracket      (TextEditor_Dummy + 0x73)

#define MUIM_AvibeEditor_UndoGroup         (TextEditor_Dummy + 0x74)

#define AVIBE_KEYREQ_FIRST       9100
#define AVIBE_KEYREQ_FIND_NEXT   (AVIBE_KEYREQ_FIRST + 0)
#define AVIBE_KEYREQ_FIND_PREV   (AVIBE_KEYREQ_FIRST + 1)
#define AVIBE_KEYREQ_GOTO_LINE   (AVIBE_KEYREQ_FIRST + 2)
#define AVIBE_KEYREQ_INDENT      (AVIBE_KEYREQ_FIRST + 3)
#define AVIBE_KEYREQ_UNINDENT    (AVIBE_KEYREQ_FIRST + 4)
#define AVIBE_KEYREQ_COMPLETE    (AVIBE_KEYREQ_FIRST + 5)

#define AVIBE_MATCH_MARK         1UL

struct MUIP_AvibeEditor_MatchBracket
{
    STACKED ULONG MethodID;
    STACKED ULONG flags;
    STACKED LONG *x;
    STACKED LONG *y;
};

struct MUIP_AvibeEditor_UndoGroup
{
    STACKED ULONG MethodID;
    STACKED ULONG begin;   /* TRUE: Gruppe beginnen, FALSE: beenden */
};

#endif /* MUI_AVIBEEDITOR_MCC_H */
