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

#ifndef AVIBE_EDITOR_CONFIG_H
#define AVIBE_EDITOR_CONFIG_H

#ifndef LIBRARIES_MUI_H
#include <libraries/mui.h>
#endif

#include <devices/inputevent.h>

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


#define MUICFG_AvibeEditor_Background       0xad000a51UL
#define MUICFG_AvibeEditor_BlinkSpeed       0xad000a52UL
#define MUICFG_AvibeEditor_BlockQual        0xad000a53UL
#define MUICFG_AvibeEditor_CheckWord        0xad000a50UL
#define MUICFG_AvibeEditor_CursorColor      0xad000a54UL
#define MUICFG_AvibeEditor_CursorTextColor  0xad000a55UL /* UNUSED */
#define MUICFG_AvibeEditor_CursorWidth      0xad000a56UL
#define MUICFG_AvibeEditor_FixedFont        0xad000a57UL
#define MUICFG_AvibeEditor_Frame            0xad000a58UL
#define MUICFG_AvibeEditor_HighlightColor   0xad000a59UL
#define MUICFG_AvibeEditor_MarkedColor      0xad000a5aUL
#define MUICFG_AvibeEditor_NormalFont       0xad000a5bUL
#define MUICFG_AvibeEditor_SetMaxPen        0xad000a5cUL /* OBSOLETE */
#define MUICFG_AvibeEditor_Smooth           0xad000a5dUL
#define MUICFG_AvibeEditor_TabSize          0xad000a5eUL
#define MUICFG_AvibeEditor_TextColor        0xad000a5fUL
#define MUICFG_AvibeEditor_UndoSize         0xad000a60UL
#define MUICFG_AvibeEditor_TypeNSpell       0xad000a61UL
#define MUICFG_AvibeEditor_LookupCmd        0xad000a62UL /* OBSOLETE */
#define MUICFG_AvibeEditor_SuggestCmd       0xad000a63UL /* OBSOLETE */
#define MUICFG_AvibeEditor_Keybindings      0xad000a64UL
#define MUICFG_AvibeEditor_SuggestKey       0xad000a65UL /* OBSOLETE */
#define MUICFG_AvibeEditor_SeparatorShine   0xad000a66UL
#define MUICFG_AvibeEditor_SeparatorShadow  0xad000a67UL
#define MUICFG_AvibeEditor_ConfigVersion    0xad000a68UL
#define MUICFG_AvibeEditor_InactiveCursor   0xad000a69UL
#define MUICFG_AvibeEditor_SelectPointer    0xad000a6aUL
#define MUICFG_AvibeEditor_InactiveColor    0xad000a6bUL
#define MUICFG_AvibeEditor_LookupExeType    0xad000a6cUL
#define MUICFG_AvibeEditor_LookupCommand    0xad000a6dUL
#define MUICFG_AvibeEditor_SuggestExeType   0xad000a6eUL
#define MUICFG_AvibeEditor_SuggestCommand   0xad000a6fUL

#define CFG_AvibeEditor_Background_Def       "2:m2"
#define CFG_AvibeEditor_BlinkSpeed_Def       0
#define CFG_AvibeEditor_BlockQual_Def        0
#define CFG_AvibeEditor_CheckWord_Def        FALSE
#define CFG_AvibeEditor_CursorColor_Def      "m0"
#define CFG_AvibeEditor_CursorWidth_Def      6
#define CFG_AvibeEditor_FixedFont_Def        ""
#define CFG_AvibeEditor_Frame_Def            "302222"
#define CFG_AvibeEditor_HighlightColor_Def   "m0"
#define CFG_AvibeEditor_MarkedColor_Def      "m6"
#define CFG_AvibeEditor_NormalFont_Def       ""
#define CFG_AvibeEditor_Smooth_Def           TRUE
#define CFG_AvibeEditor_TabSize_Def          4
#define CFG_AvibeEditor_TextColor_Def        "m5"
#define CFG_AvibeEditor_UndoSize_Def         500
#define CFG_AvibeEditor_TypeNSpell_Def       FALSE
#define CFG_AvibeEditor_SeparatorShine_Def   "m1"
#define CFG_AvibeEditor_SeparatorShadow_Def  "m3"
#define CFG_AvibeEditor_InactiveCursor_Def   TRUE
#define CFG_AvibeEditor_SelectPointer_Def    TRUE
#define CFG_AvibeEditor_InactiveColor_Def    "m3"
#define CFG_AvibeEditor_LookupExeType_Def    0
#define CFG_AvibeEditor_LookupCommand_Def    ""
#define CFG_AvibeEditor_SuggestExeType_Def   1
#define CFG_AvibeEditor_SuggestCommand_Def   "\"Open('f', 'T:Matches', 'W');WriteLn('f', '%s');Close('f')"

#if !defined(__AROS__) && defined(__PPC__)
  #if defined(__GNUC__)
    #pragma pack(2)
  #elif defined(__VBCC__)
    #pragma amiga-align
  #endif
#endif

#ifdef __cplusplus
}
#endif

#endif /* AVIBE_EDITOR_CONFIG_H */
