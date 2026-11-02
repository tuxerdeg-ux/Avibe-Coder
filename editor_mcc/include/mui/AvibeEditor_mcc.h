/*
 * AvibeEditor.mcc - editor class of Avibe Coder.
 *
 * Based on a LGPL 2.1 text editor class (see the license block below and
 * AVIBE-CHANGES.md in the parent directory). This is a MODIFIED version.
 * All attributes and methods of the class are declared here: the basic
 * MUIA_AvibeEditor_#?, MUIM_AvibeEditor_#? and MUIV_AvibeEditor_#?
 * identifiers followed by the Avibe extensions.
 */

#ifndef MUI_AVIBEEDITOR_MCC_H
#define MUI_AVIBEEDITOR_MCC_H

/***************************************************************************

 TextEditor.mcc - Textediting MUI Custom Class
 Copyright (C) 1997-2000 Allan Odgaard
 Copyright (C) 2005-2021 TextEditor.mcc Open Source Team

 This library is free software; you can redistribute it and/or
 modify it under the terms of the GNU Lesser General Public
 License as published by the Free Software Foundation; either
 version 2.1 of the License, or (at your option) any later version.

 This library is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 Lesser General Public License for more details.

 TextEditor class Support Site:  http://www.sf.net/projects/texteditor-mcc

 $Id$

***************************************************************************/

#ifndef EXEC_TYPES_H
#include <exec/types.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

#if !defined(__AROS__) && defined(__PPC__)
  #if defined(__GNUC__)
    #pragma pack(2)
  #elif defined(__VBCC__)
    #pragma amiga-align
  #endif
#endif

/***********************************************************************/

// STACKED ensures proper alignment on AROS 64 bit systems
#if !defined(__AROS__) && !defined(STACKED)
#define STACKED
#endif

/***********************************************************************/

#define MUIC_AvibeEditor    "AvibeEditor.mcc"

#if defined(__AROS__) && !defined(NO_INLINE_STDARG)
#define AvibeEditorObject   MUIOBJMACRO_START(MUIC_AvibeEditor)
#else
#define AvibeEditorObject   MUI_NewObject(MUIC_AvibeEditor
#endif

#define AvibeEditor_Dummy   (0xad000000UL)

#define MUIA_AvibeEditor_Contents              (AvibeEditor_Dummy + 0x02)
#define MUIA_AvibeEditor_CursorX               (AvibeEditor_Dummy + 0x04)
#define MUIA_AvibeEditor_CursorY               (AvibeEditor_Dummy + 0x05)
#define MUIA_AvibeEditor_DoubleClickHook       (AvibeEditor_Dummy + 0x06)
#define MUIA_AvibeEditor_TypeAndSpell          (AvibeEditor_Dummy + 0x07)
#define MUIA_AvibeEditor_ExportHook            (AvibeEditor_Dummy + 0x08)
#define MUIA_AvibeEditor_ExportWrap            (AvibeEditor_Dummy + 0x09)
#define MUIA_AvibeEditor_FixedFont             (AvibeEditor_Dummy + 0x0a)
#define MUIA_AvibeEditor_Flow                  (AvibeEditor_Dummy + 0x0b)
#define MUIA_AvibeEditor_HasChanged            (AvibeEditor_Dummy + 0x0c)
#define MUIA_AvibeEditor_Prop_DeltaFactor      (AvibeEditor_Dummy + 0x0d)
#define MUIA_AvibeEditor_ImportHook            (AvibeEditor_Dummy + 0x0e)
#define MUIA_AvibeEditor_InsertMode            (AvibeEditor_Dummy + 0x0f)
#define MUIA_AvibeEditor_ImportWrap            (AvibeEditor_Dummy + 0x10)
#define MUIA_AvibeEditor_KeyBindings           (AvibeEditor_Dummy + 0x11)
#define MUIA_AvibeEditor_UndoAvailable         (AvibeEditor_Dummy + 0x12)
#define MUIA_AvibeEditor_RedoAvailable         (AvibeEditor_Dummy + 0x13)
#define MUIA_AvibeEditor_AreaMarked            (AvibeEditor_Dummy + 0x14)
#define MUIA_AvibeEditor_Prop_Entries          (AvibeEditor_Dummy + 0x15)
#define MUIA_AvibeEditor_Prop_Visible          (AvibeEditor_Dummy + 0x16)
#define MUIA_AvibeEditor_Quiet                 (AvibeEditor_Dummy + 0x17)
#define MUIA_AvibeEditor_NumLock               (AvibeEditor_Dummy + 0x18)
#define MUIA_AvibeEditor_ReadOnly              (AvibeEditor_Dummy + 0x19)
#define MUIA_AvibeEditor_Slider                (AvibeEditor_Dummy + 0x1a)
#define MUIA_AvibeEditor_InVirtualGroup        (AvibeEditor_Dummy + 0x1b)
#define MUIA_AvibeEditor_StyleBold             (AvibeEditor_Dummy + 0x1c)
#define MUIA_AvibeEditor_StyleItalic           (AvibeEditor_Dummy + 0x1d)
#define MUIA_AvibeEditor_StyleUnderline        (AvibeEditor_Dummy + 0x1e)
#define MUIA_AvibeEditor_Prop_First            (AvibeEditor_Dummy + 0x20)
#define MUIA_AvibeEditor_WrapBorder            (AvibeEditor_Dummy + 0x21)
#define MUIA_AvibeEditor_Separator             (AvibeEditor_Dummy + 0x2c)
#define MUIA_AvibeEditor_Pen                   (AvibeEditor_Dummy + 0x2e)
#define MUIA_AvibeEditor_ColorMap              (AvibeEditor_Dummy + 0x2f)
#define MUIA_AvibeEditor_MultiColorQuoting     (AvibeEditor_Dummy + 0x31)
#define MUIA_AvibeEditor_Rows                  (AvibeEditor_Dummy + 0x32)
#define MUIA_AvibeEditor_Columns               (AvibeEditor_Dummy + 0x33)
#define MUIA_AvibeEditor_AutoClip              (AvibeEditor_Dummy + 0x34)
#define MUIA_AvibeEditor_CursorPosition        (AvibeEditor_Dummy + 0x35)
#define MUIA_AvibeEditor_KeyUpFocus            (AvibeEditor_Dummy + 0x36)
#define MUIA_AvibeEditor_UndoLevels            (AvibeEditor_Dummy + 0x38)
#define MUIA_AvibeEditor_WrapMode              (AvibeEditor_Dummy + 0x39)
#define MUIA_AvibeEditor_ActiveObjectOnClick   (AvibeEditor_Dummy + 0x3a)
#define MUIA_AvibeEditor_PasteStyles           (AvibeEditor_Dummy + 0x3b)
#define MUIA_AvibeEditor_PasteColors           (AvibeEditor_Dummy + 0x3c)
#define MUIA_AvibeEditor_ConvertTabs           (AvibeEditor_Dummy + 0x3d)
#define MUIA_AvibeEditor_WrapWords             (AvibeEditor_Dummy + 0x3e)
#define MUIA_AvibeEditor_TabSize               (AvibeEditor_Dummy + 0x3f)
#define MUIA_AvibeEditor_Keywords              (AvibeEditor_Dummy + 0x40)
#define MUIA_AvibeEditor_MatchedKeyword        (AvibeEditor_Dummy + 0x41)
#define MUIA_AvibeEditor_CursorIndex           (AvibeEditor_Dummy + 0x42)
#define MUIA_AvibeEditor_RGBMode               (AvibeEditor_Dummy + 0x45)
#define MUIA_AvibeEditor_HorizontalSlider      (AvibeEditor_Dummy + 0x46)
#define MUIA_AvibeEditor_GlobalFlow            (AvibeEditor_Dummy + 0x4a)
#define MUIA_AvibeEditor_ContentsChanged       (AvibeEditor_Dummy + 0x4b)
#define MUIA_AvibeEditor_MetaDataChanged       (AvibeEditor_Dummy + 0x4c)
#define MUIA_AvibeEditor_InactiveContents      (AvibeEditor_Dummy + 0x4d)
#define MUIA_AvibeEditor_FreeHoriz             (AvibeEditor_Dummy + 0x4f)
#define MUIA_AvibeEditor_FreeVert              (AvibeEditor_Dummy + 0x50)

#define MUIM_AvibeEditor_HandleError           (AvibeEditor_Dummy + 0x1f)
#define MUIM_AvibeEditor_AddKeyBindings        (AvibeEditor_Dummy + 0x22)
#define MUIM_AvibeEditor_ARexxCmd              (AvibeEditor_Dummy + 0x23)
#define MUIM_AvibeEditor_ClearText             (AvibeEditor_Dummy + 0x24)
#define MUIM_AvibeEditor_ExportText            (AvibeEditor_Dummy + 0x25)
#define MUIM_AvibeEditor_InsertText            (AvibeEditor_Dummy + 0x26)
#define MUIM_AvibeEditor_MacroBegin            (AvibeEditor_Dummy + 0x27)
#define MUIM_AvibeEditor_MacroEnd              (AvibeEditor_Dummy + 0x28)
#define MUIM_AvibeEditor_MacroExecute          (AvibeEditor_Dummy + 0x29)
#define MUIM_AvibeEditor_Replace               (AvibeEditor_Dummy + 0x2a)
#define MUIM_AvibeEditor_Search                (AvibeEditor_Dummy + 0x2b)
#define MUIM_AvibeEditor_MarkText              (AvibeEditor_Dummy + 0x2c)
#define MUIM_AvibeEditor_QueryKeyAction        (AvibeEditor_Dummy + 0x2d)
#define MUIM_AvibeEditor_SetBlock              (AvibeEditor_Dummy + 0x2e)
#define MUIM_AvibeEditor_BlockInfo             (AvibeEditor_Dummy + 0x30)
#define MUIM_AvibeEditor_ExportBlock           (AvibeEditor_Dummy + 0x37)
#define MUIM_AvibeEditor_CursorXYToIndex       (AvibeEditor_Dummy + 0x43)
#define MUIM_AvibeEditor_IndexToCursorXY       (AvibeEditor_Dummy + 0x44)
#define MUIM_AvibeEditor_Redraw                (AvibeEditor_Dummy + 0x45)
#define MUIM_AvibeEditor_TestPos               (AvibeEditor_Dummy + 0x4e)

struct MUIP_AvibeEditor_ARexxCmd          { STACKED ULONG MethodID; STACKED STRPTR command; };
struct MUIP_AvibeEditor_BlockInfo         { STACKED ULONG MethodID; STACKED LONG *startx; STACKED LONG *starty; STACKED LONG *stopx; STACKED LONG *stopy; };
struct MUIP_AvibeEditor_ClearText         { STACKED ULONG MethodID; };
struct MUIP_AvibeEditor_ExportBlock       { STACKED ULONG MethodID; STACKED ULONG flags; STACKED LONG startx; STACKED LONG starty; STACKED LONG stopx; STACKED LONG stopy; };
struct MUIP_AvibeEditor_ExportText        { STACKED ULONG MethodID; };
struct MUIP_AvibeEditor_HandleError       { STACKED ULONG MethodID; STACKED ULONG errorcode; }; /* See below for error codes */
struct MUIP_AvibeEditor_InsertText        { STACKED ULONG MethodID; STACKED STRPTR text; STACKED LONG pos; }; /* See below for positions */
struct MUIP_AvibeEditor_Replace           { STACKED ULONG MethodID; STACKED STRPTR NewString; STACKED ULONG Flags; };
struct MUIP_AvibeEditor_Search            { STACKED ULONG MethodID; STACKED STRPTR SearchString; STACKED ULONG Flags; };
struct MUIP_AvibeEditor_MarkText          { STACKED ULONG MethodID; STACKED LONG start_crsr_x; STACKED LONG start_crsr_y; STACKED LONG stop_crsr_x; STACKED LONG stop_crsr_y; };
struct MUIP_AvibeEditor_QueryKeyAction    { STACKED ULONG MethodID; STACKED ULONG keyAction; };
struct MUIP_AvibeEditor_SetBlock          { STACKED ULONG MethodID; STACKED LONG startx; STACKED LONG starty; STACKED LONG stopx; STACKED LONG stopy; STACKED ULONG operation; STACKED ULONG value; };
struct MUIP_AvibeEditor_CursorXYToIndex   { STACKED ULONG MethodID; STACKED LONG x; STACKED LONG y; STACKED LONG *index; };
struct MUIP_AvibeEditor_IndexToCursorXY   { STACKED ULONG MethodID; STACKED LONG index; STACKED LONG *x; STACKED LONG *y; };
struct MUIP_AvibeEditor_Redraw            { STACKED ULONG MethodID; STACKED LONG flags; };
struct MUIP_AvibeEditor_TestPos           { STACKED ULONG MethodID; STACKED LONG mx; STACKED LONG my; STACKED LONG *index; STACKED LONG *cursorx; STACKED LONG *cursory; };

#define MUIV_AvibeEditor_ExportHook_Plain       0x00000000UL
#define MUIV_AvibeEditor_ExportHook_EMail       0x00000001UL
#define MUIV_AvibeEditor_ExportHook_NoStyle     0x00000002UL

#define MUIV_AvibeEditor_Flow_Left              0x00000000UL
#define MUIV_AvibeEditor_Flow_Center            0x00000001UL
#define MUIV_AvibeEditor_Flow_Right             0x00000002UL
#define MUIV_AvibeEditor_Flow_Justified         0x00000003UL

#define MUIV_AvibeEditor_ImportHook_Plain       0x00000000UL
#define MUIV_AvibeEditor_ImportHook_EMail       0x00000002UL
#define MUIV_AvibeEditor_ImportHook_MIME        0x00000003UL
#define MUIV_AvibeEditor_ImportHook_MIMEQuoted  0x00000004UL

#define MUIV_AvibeEditor_InsertText_Cursor      0x00000000UL
#define MUIV_AvibeEditor_InsertText_Top         0x00000001UL
#define MUIV_AvibeEditor_InsertText_Bottom      0x00000002UL

/* Values for MUIA_AvibeEditor_WrapMode */
#define MUIV_AvibeEditor_WrapMode_NoWrap        0x00000000UL
#define MUIV_AvibeEditor_WrapMode_SoftWrap      0x00000001UL
#define MUIV_AvibeEditor_WrapMode_HardWrap      0x00000002UL

/* Values for MUIA_AvibeEditor_TabSize */
#define MUIV_AvibeEditor_TabSize_Default        0

/* Values for MUIM_AvibeEditor_MarkText */
#define MUIV_AvibeEditor_MarkText_All           (-1)
#define MUIV_AvibeEditor_MarkText_None          (-1)

/* Values for MUIM_AvibeEditor_SetBlock */
#define MUIV_AvibeEditor_SetBlock_Min           (-1)
#define MUIV_AvibeEditor_SetBlock_Max           (-2)

/* Flags for MUIM_AvibeEditor_Search */
#define MUIF_AvibeEditor_Search_FromTop         (1 << 0)
#define MUIF_AvibeEditor_Search_Next            (1 << 1)
#define MUIF_AvibeEditor_Search_CaseSensitive   (1 << 2)
#define MUIF_AvibeEditor_Search_DOSPattern      (1 << 3)
#define MUIF_AvibeEditor_Search_Backwards       (1 << 4)

/* Flags for MUIM_AvibeEditor_ExportBlock */
#define MUIF_AvibeEditor_ExportBlock_FullLines  (1 << 0)
#define MUIF_AvibeEditor_ExportBlock_TakeBlock  (1 << 1)

/* Flags for MUIM_AvibeEditor_SetBlock */
#define MUIF_AvibeEditor_SetBlock_Color           (1 << 0)
#define MUIF_AvibeEditor_SetBlock_StyleBold       (1 << 1)
#define MUIF_AvibeEditor_SetBlock_StyleItalic     (1 << 2)
#define MUIF_AvibeEditor_SetBlock_StyleUnderline  (1 << 3)
#define MUIF_AvibeEditor_SetBlock_Flow            (1 << 4)

/* Error codes given as argument to MUIM_AvibeEditor_HandleError */
#define Error_ClipboardIsEmpty         0x01
#define Error_ClipboardIsNotFTXT       0x02
#define Error_MacroBufferIsFull        0x03
#define Error_MemoryAllocationFailed   0x04
#define Error_NoAreaMarked             0x05
#define Error_NoMacroDefined           0x06
#define Error_NothingToRedo            0x07
#define Error_NothingToUndo            0x08
#define Error_NotEnoughUndoMem         0x09 /* This will cause all the stored undos to be freed */
#define Error_StringNotFound           0x0a
#define Error_NoBookmarkInstalled      0x0b
#define Error_BookmarkHasBeenLost      0x0c

struct ClickMessage
{
  STACKED STRPTR  LineContents;  /* This field is ReadOnly!!! */
  STACKED ULONG   ClickPosition;
  STACKED ULONG   Qualifier;     /* V15.26+, a possible qualifier that was pressed during the double click */
};

/* Definitions for Separator type */
#define LNSB_Top             0 /* Mutual exclude: */
#define LNSB_Middle          1 /* Placement of    */
#define LNSB_Bottom          2 /*  the separator  */
#define LNSB_StrikeThru      3 /* Let separator go thru the textfont */
#define LNSB_Thick           4 /* Extra thick separator */

#define LNSF_None            0
#define LNSF_Top             (1<<LNSB_Top)
#define LNSF_Middle          (1<<LNSB_Middle)
#define LNSF_Bottom          (1<<LNSB_Bottom)
#define LNSF_StrikeThru      (1<<LNSB_StrikeThru)
#define LNSF_Thick           (1<<LNSB_Thick)

/* Keyaction definitions */
#define MUIV_AvibeEditor_KeyAction_Up              0x00
#define MUIV_AvibeEditor_KeyAction_Down            0x01
#define MUIV_AvibeEditor_KeyAction_Left            0x02
#define MUIV_AvibeEditor_KeyAction_Right           0x03
#define MUIV_AvibeEditor_KeyAction_PageUp          0x04
#define MUIV_AvibeEditor_KeyAction_PageDown        0x05
#define MUIV_AvibeEditor_KeyAction_StartOfLine     0x06
#define MUIV_AvibeEditor_KeyAction_EndOfLine       0x07
#define MUIV_AvibeEditor_KeyAction_Top             0x08
#define MUIV_AvibeEditor_KeyAction_Bottom          0x09
#define MUIV_AvibeEditor_KeyAction_PrevWord        0x0a
#define MUIV_AvibeEditor_KeyAction_NextWord        0x0b
#define MUIV_AvibeEditor_KeyAction_PrevLine        0x0c
#define MUIV_AvibeEditor_KeyAction_NextLine        0x0d
#define MUIV_AvibeEditor_KeyAction_PrevSentence    0x0e
#define MUIV_AvibeEditor_KeyAction_NextSentence    0x0f
#define MUIV_AvibeEditor_KeyAction_SuggestWord     0x10
#define MUIV_AvibeEditor_KeyAction_Backspace       0x11
#define MUIV_AvibeEditor_KeyAction_Delete          0x12
#define MUIV_AvibeEditor_KeyAction_Return          0x13
#define MUIV_AvibeEditor_KeyAction_Tab             0x14
#define MUIV_AvibeEditor_KeyAction_Cut             0x15
#define MUIV_AvibeEditor_KeyAction_Copy            0x16
#define MUIV_AvibeEditor_KeyAction_Paste           0x17
#define MUIV_AvibeEditor_KeyAction_Undo            0x18
#define MUIV_AvibeEditor_KeyAction_Redo            0x19
#define MUIV_AvibeEditor_KeyAction_DelBOL          0x1a
#define MUIV_AvibeEditor_KeyAction_DelEOL          0x1b
#define MUIV_AvibeEditor_KeyAction_DelBOW          0x1c
#define MUIV_AvibeEditor_KeyAction_DelEOW          0x1d
#define MUIV_AvibeEditor_KeyAction_NextGadget      0x1e
#define MUIV_AvibeEditor_KeyAction_GotoBookmark1   0x1f
#define MUIV_AvibeEditor_KeyAction_GotoBookmark2   0x20
#define MUIV_AvibeEditor_KeyAction_GotoBookmark3   0x21
#define MUIV_AvibeEditor_KeyAction_SetBookmark1    0x22
#define MUIV_AvibeEditor_KeyAction_SetBookmark2    0x23
#define MUIV_AvibeEditor_KeyAction_SetBookmark3    0x24
#define MUIV_AvibeEditor_KeyAction_DelLine         0x25
#define MUIV_AvibeEditor_KeyAction_SelectAll       0x26
#define MUIV_AvibeEditor_KeyAction_SelectNone      0x27

/* result structure for MUIM_AvibeEditor_QueryKeyAction */
struct MUIP_AvibeEditor_Keybinding
{
  STACKED const UWORD code;       // the RAWKEY code      read only
  STACKED const ULONG qualifier;  // the Qualifier flags  read only
  STACKED const UWORD action;     // the keyaction        read only
};


/***********************************************************************/
/* Avibe extensions                                                    */
/***********************************************************************/

/*
 * MUIA_AvibeEditor_LineNumbers -- [ISG], BOOL
 *   Shows a line number gutter at the left edge of the text area. The gutter
 *   is part of the object (inner left margin), is drawn together with the
 *   text and follows scrolling and editing automatically. Only supported with
 *   MUIV_AvibeEditor_WrapMode_NoWrap. Defaults to FALSE.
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
 *   not touched. Use together with MUIA_AvibeEditor_ConvertTabs = FALSE to
 *   keep real TAB characters in the text. Defaults to FALSE.
 *
 * MUIA_AvibeEditor_Folding -- [ISG], BOOL
 *   Enables code folding. A fold symbol column is added to the gutter; a
 *   click on the symbol collapses or expands a block (curly braces
 *   "{ ... }" or "region" / "endregion" comment markers). Collapsed blocks
 *   show only their first line followed by "...". The text is never
 *   changed. Editing text next to a collapsed block expands the folds.
 *   Only supported with MUIV_AvibeEditor_WrapMode_NoWrap. Defaults to FALSE.
 *
 * MUIA_AvibeEditor_FoldedBlocks -- [..G], ULONG
 *   Number of currently collapsed blocks.
 */
#define MUIA_AvibeEditor_LineNumbers       (AvibeEditor_Dummy + 0x60)
#define MUIA_AvibeEditor_LineNumberDigits  (AvibeEditor_Dummy + 0x61)
#define MUIA_AvibeEditor_ShowWhitespace    (AvibeEditor_Dummy + 0x62)
#define MUIA_AvibeEditor_Folding           (AvibeEditor_Dummy + 0x63)
#define MUIA_AvibeEditor_FoldedBlocks      (AvibeEditor_Dummy + 0x64)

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

#define MUIA_AvibeEditor_Settings          (AvibeEditor_Dummy + 0x65)

/*
 * MUIM_AvibeEditor_FoldAll -- collapse all foldable blocks of the outermost
 *   level (markers, braces, indentation). Needs MUIA_AvibeEditor_Folding.
 * MUIM_AvibeEditor_UnfoldAll -- expand all collapsed blocks.
 * Both methods take no parameters.
 */
#define MUIM_AvibeEditor_FoldAll           (AvibeEditor_Dummy + 0x70)
#define MUIM_AvibeEditor_UnfoldAll         (AvibeEditor_Dummy + 0x71)

/*
 * Syntax colouring. The application supplies a hook that splits a line into
 * coloured ranges (the tokenizer lives in avibe.library); the editor walks
 * over all lines and stores the colours with the lines. The colours are only
 * a display layer: they are not part of the undo buffer, do not set
 * MUIA_AvibeEditor_HasChanged and are never written by the export hooks.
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

#define MUIA_AvibeEditor_SyntaxHook        (AvibeEditor_Dummy + 0x66)
#define MUIA_AvibeEditor_SyntaxColors      (AvibeEditor_Dummy + 0x67)
#define MUIM_AvibeEditor_Colorize          (AvibeEditor_Dummy + 0x72)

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
#define MUIA_AvibeEditor_AutoIndent        (AvibeEditor_Dummy + 0x68)
#define MUIM_AvibeEditor_MatchBracket      (AvibeEditor_Dummy + 0x73)

#define MUIM_AvibeEditor_UndoGroup         (AvibeEditor_Dummy + 0x74)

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

#if !defined(__AROS__) && defined(__PPC__)
  #if defined(__GNUC__)
    #pragma pack()
  #elif defined(__VBCC__)
    #pragma default-align
  #endif
#endif

#ifdef __cplusplus
}
#endif

#endif /* MUI_AVIBEEDITOR_MCC_H */
