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

#include <string.h>
#include <stdlib.h>

#include <exec/memory.h>
#include <libraries/mui.h>
#include <clib/alib_protos.h>
#include <proto/muimaster.h>
#include <proto/intuition.h>
#include <proto/diskfont.h>
#include <proto/graphics.h>
#include <proto/keymap.h>
#include <proto/exec.h>
#include <proto/dos.h>

#include "avibe_config.h"
#include "private.h"
#include "Debug.h"

/// ConfigItem()
// Like MUIM_GetConfigItem, but first looks at the settings handed over by the
// application (MUIA_AvibeEditor_Settings). Returns TRUE and a pointer to the
// value in the same format MUI uses (pen spec, string or ULONG).
static BOOL ConfigItem(struct InstData *data, Object *obj, ULONG id, IPTR *out)
{
  const struct AvibeEditorSettings *ovr = &data->settings;

  switch(id)
  {
    case MUICFG_AvibeEditor_TabSize:
      if(isFlagSet(ovr->flags, AVIBE_EDSET_TABSIZE))
      {
        data->cfgValue = ovr->tabSize;
        *out = (IPTR)&data->cfgValue;
        return TRUE;
      }
    break;

    case MUICFG_AvibeEditor_CursorWidth:
      if(isFlagSet(ovr->flags, AVIBE_EDSET_CURSORWIDTH))
      {
        data->cfgValue = ovr->cursorWidth;
        *out = (IPTR)&data->cfgValue;
        return TRUE;
      }
    break;

    case MUICFG_AvibeEditor_BlinkSpeed:
      if(isFlagSet(ovr->flags, AVIBE_EDSET_BLINKSPEED))
      {
        data->cfgValue = ovr->blinkSpeed;
        *out = (IPTR)&data->cfgValue;
        return TRUE;
      }
    break;

    case MUICFG_AvibeEditor_FixedFont:
      if(isFlagSet(ovr->flags, AVIBE_EDSET_FONT))
      {
        *out = (IPTR)ovr->fixedFont;
        return TRUE;
      }
    break;

    case MUICFG_AvibeEditor_TextColor:
      if(isFlagSet(ovr->flags, AVIBE_EDSET_TEXTCOLOR))
      {
        *out = (IPTR)ovr->textColor;
        return TRUE;
      }
    break;

    case MUICFG_AvibeEditor_MarkedColor:
      if(isFlagSet(ovr->flags, AVIBE_EDSET_MARKEDCOLOR))
      {
        *out = (IPTR)ovr->markedColor;
        return TRUE;
      }
    break;

    case MUICFG_AvibeEditor_Background:
      if(isFlagSet(ovr->flags, AVIBE_EDSET_BACKGROUND))
      {
        // the background is stored as an image spec: "2:" + pen spec
        strlcpy(data->cfgBackground, "2:", sizeof(data->cfgBackground));
        strlcat(data->cfgBackground, ovr->backgroundColor, sizeof(data->cfgBackground));
        *out = (IPTR)data->cfgBackground;
        return TRUE;
      }
    break;

    default:
    break;
  }

  return (BOOL)DoMethod(obj, MUIM_GetConfigItem, id, out);
}

///
/// GetFont()
static struct TextFont *GetFont(struct InstData *data, Object *obj, long attr, const char *def)
{
  struct TextFont *font = NULL;
  char *setting;

  ENTER();

  if(ConfigItem(data, obj, attr, (IPTR *)&setting) == FALSE)
    setting = (char *)def;

  if(setting != NULL && setting[0] != '\0')
  {
    char *fontname;
    int fontnameLen;

    fontnameLen = strlen(setting)+6;
    if((fontname = AllocVecShared(fontnameLen, MEMF_CLEAR)) != NULL)
    {
      char *sizePtr;
      struct TextAttr textAttr;

      textAttr.ta_Name = fontname;
      textAttr.ta_YSize = 8;
      textAttr.ta_Style = FS_NORMAL;
      textAttr.ta_Flags = 0;

      strlcpy(fontname, setting, fontnameLen);
      if((sizePtr = strchr(fontname, '/')) != NULL)
      {
        LONG size;

        StrToLong(sizePtr + 1, &size);
        strlcpy(sizePtr, ".font", fontnameLen-(sizePtr-fontname));
        textAttr.ta_YSize = size;
      }

      font = OpenDiskFont(&textAttr);
    }

    FreeVec(fontname);
  }

  RETURN(font);
  return font;
}

///
/// SetCol()
static LONG SetCol(struct InstData *data, Object *obj, long item, const void *def)
{
  struct MUI_PenSpec *spec;
  LONG pen;

  ENTER();

  if(ConfigItem(data, obj, item, (IPTR *)&spec))
    pen = MUI_ObtainPen(muiRenderInfo(obj), spec, 0L);
  else
    pen = MUI_ObtainPen(muiRenderInfo(obj), (struct MUI_PenSpec *)def, 0L);

  RETURN(pen);
  return pen;
}

///
/// StringToRGB()
void StringToRGB(const char *str, ULONG *rgb)
{
  size_t len;

  ENTER();

  len = strlen(str);
  if(len == 0)
  {
    *rgb = 0xff000000;
  }
  else if(len == 6)
  {
    // "rrggbb"
    *rgb = 0xff000000 | strtoul(str, NULL, 16);
  }
  else
  {
    // "rrrrrrrr,gggggggg,bbbbbbbb"
    ULONG tmp;

    *rgb = 0xff000000;
    tmp = strtoul(&str[ 0], NULL, 16);
    *rgb |= ((tmp >> 24) & 0xff) << 16;
    tmp = strtoul(&str[ 9], NULL, 16);
    *rgb |= ((tmp >> 24) & 0xff) << 8;
    tmp = strtoul(&str[18], NULL, 16);
    *rgb |= ((tmp >> 24) & 0xff) << 0;
  }
}

///
/// GetPenAndRGB()
LONG GetPenAndRGB(struct InstData *data, LONG item, CONST_APTR def, ULONG *rgb)
{
  struct MUI_PenSpec *spec;
  LONG pen;
  BOOL haveRGB;

  ENTER();

  if(ConfigItem(data, data->object, item, (IPTR *)&spec) == FALSE)
    spec = (struct MUI_PenSpec *)def;

  #if !defined(__AROS__)
  if(spec != NULL &&
     spec->buf[0] == 'r')
  {
    StringToRGB(&spec->buf[1], rgb);
    haveRGB = TRUE;
  }
  #else
  if(spec != NULL &&
     spec->ps_buf[0] == 'r')
  {
    StringToRGB(&spec->ps_buf[1], rgb);
    haveRGB = TRUE;
  }
  #endif
  else
  {
    haveRGB = FALSE;
  }

  if(data->rgbMode == FALSE || isFlagClear(data->flags, FLG_Truecolor) || haveRGB == FALSE)
    pen = MUI_ObtainPen(muiRenderInfo(data->object), spec, 0);
  else
    pen = -1;

  if(haveRGB == FALSE && pen != -1)
  {
    ULONG rgb3[3];

    GetRGB32(_screen(data->object)->ViewPort.ColorMap, MUIPEN(pen), 1, rgb3);
    *rgb = 0xff000000 | ((rgb3[0] >> 24) & 0xff) << 16 | ((rgb3[1] >> 24) & 0xff) << 8 | ((rgb3[2] >> 24) & 0xff) << 0;
  }

  RETURN(pen);
  return pen;
}

///
/// InitConfig()
void InitConfig(struct IClass *cl, Object *obj)
{
  struct InstData *data = INST_DATA(cl, obj);
  IPTR setting = 0;
  LONG value;
  BOOL loadDefaultKeys = FALSE;
  LONG oldTabSize = data->TabSize;

  ENTER();

  data->textColor         = GetPenAndRGB(data, MUICFG_AvibeEditor_TextColor, CFG_AvibeEditor_TextColor_Def, &data->textRGB);
  data->highlightColor    = GetPenAndRGB(data, MUICFG_AvibeEditor_HighlightColor, CFG_AvibeEditor_HighlightColor_Def, &data->highlightRGB);

  data->cursorcolor       = SetCol(data, obj, MUICFG_AvibeEditor_CursorColor,     CFG_AvibeEditor_CursorColor_Def);
  data->markedcolor       = SetCol(data, obj, MUICFG_AvibeEditor_MarkedColor,     CFG_AvibeEditor_MarkedColor_Def);
  data->separatorshine    = SetCol(data, obj, MUICFG_AvibeEditor_SeparatorShine,  CFG_AvibeEditor_SeparatorShine_Def);
  data->separatorshadow   = SetCol(data, obj, MUICFG_AvibeEditor_SeparatorShadow, CFG_AvibeEditor_SeparatorShadow_Def);
  data->inactivecolor     = SetCol(data, obj, MUICFG_AvibeEditor_InactiveColor,   CFG_AvibeEditor_InactiveColor_Def);

  if(isFlagClear(data->flags, FLG_OwnBackground))
  {
    IPTR background = MUII_BACKGROUND;

    data->backgroundcolor = -1;

    if(ConfigItem(data, obj, MUICFG_AvibeEditor_Background, &setting) && setting != 0)
    {
      char *bg_setting = (char *)setting;

      if(bg_setting[0] == '2' && bg_setting[1] == ':' )
      {
        struct MUI_PenSpec *spec = (struct MUI_PenSpec *)(bg_setting+2);

        data->backgroundcolor = MUI_ObtainPen(muiRenderInfo(obj), spec, 0L);
      }

      background = (IPTR)setting;
    }
    set(obj, MUIA_Background, background);
  }
  else
  {
    data->backgroundcolor   = SetCol(data, obj, MUICFG_AvibeEditor_Background, CFG_AvibeEditor_Background_Def);
  }

  if(ConfigItem(data, obj, MUICFG_AvibeEditor_TabSize, &setting))
  {
    ULONG size = MINMAX(2, *(ULONG *)setting, 12);

    // use the configured value only if the TAB size is not yet overridden
    if(isFlagClear(data->flags, FLG_ForcedTabSize))
      data->TabSize = size;

    // remember the configured value in case the TAB size is being reset to the default value
    data->GlobalTabSize = size;
  }
  else
  {
    // assume the default value for both
    data->TabSize = CFG_AvibeEditor_TabSize_Def;
    data->GlobalTabSize = CFG_AvibeEditor_TabSize_Def;
  }

  if(ConfigItem(data, obj, MUICFG_AvibeEditor_CursorWidth, &setting))
    data->CursorWidth = MINMAX(1, *(long *)setting, 6);
  else
    data->CursorWidth = CFG_AvibeEditor_CursorWidth_Def;

  if(isFlagSet(data->flags, FLG_OwnFont))
  {
    set(obj, MUIA_Font, data->ownfont);
  }
  else
  {
    data->normalfont = GetFont(data, obj, MUICFG_AvibeEditor_NormalFont, CFG_AvibeEditor_NormalFont_Def);
    data->fixedfont = GetFont(data, obj, MUICFG_AvibeEditor_FixedFont, CFG_AvibeEditor_FixedFont_Def);

    if(data->fixedfont != NULL && isFlagSet(data->fixedfont->tf_Flags, FPF_PROPORTIONAL))
    {
      // somehow the user managed to choose a proportional font as fixed font,
      // reject this one and fall back to MUI's internal fixed font if required
      CloseFont(data->fixedfont);
      data->fixedfont = NULL;
    }

    if(data->use_fixedfont == TRUE && data->fixedfont == NULL)
      set(obj, MUIA_Font, MUIV_Font_Fixed);
    else if(data->normalfont == NULL)
      set(obj, MUIA_Font, MUIV_Font_Normal);
  }

  if(ConfigItem(data, obj, MUICFG_AvibeEditor_BlockQual, &setting))
    value = *(LONG *)setting;
  else
    value = CFG_AvibeEditor_BlockQual_Def;
  switch(value)
  {
    default:
    case 0:
      data->blockqual = IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT;
      break;
    case 1:
      data->blockqual = IEQUALIFIER_CONTROL;
      break;
    case 2:
      data->blockqual = IEQUALIFIER_LALT | IEQUALIFIER_RALT;
      break;
    case 3:
      data->blockqual = 0;
      break;
  }

  data->BlinkSpeed = 0;
  if(ConfigItem(data, obj, MUICFG_AvibeEditor_BlinkSpeed, &setting))
    value = *(LONG *)setting;
  else
    value = CFG_AvibeEditor_BlinkSpeed_Def;
  if(value != 0)
  {
    data->blinkhandler.ihn_Object    = obj;
    data->blinkhandler.ihn_Millis    = MINMAX(1, value, 20) * 25;
    data->blinkhandler.ihn_Method    = MUIM_AvibeEditor_ToggleCursor;
    data->blinkhandler.ihn_Flags     = MUIIHNF_TIMER;
    data->BlinkSpeed = 1;
  }

  if(isFlagClear(data->flags, FLG_OwnFrame))
  {
    if(MUIMasterBase->lib_Version >= 20)
      set(obj, MUIA_Frame, ConfigItem(data, obj, MUICFG_AvibeEditor_Frame, &setting) ? (STRPTR)setting : (STRPTR)CFG_AvibeEditor_Frame_Def);
    else
      set(obj, MUIA_Frame, MUIV_Frame_String);
  }

  if(ConfigItem(data, obj, MUICFG_AvibeEditor_TypeNSpell, &setting))
    data->TypeAndSpell = *(LONG *)setting;
  else
    data->TypeAndSpell = CFG_AvibeEditor_TypeNSpell_Def;
  set(obj, MUIA_AvibeEditor_TypeAndSpell, data->TypeAndSpell);

  if(ConfigItem(data, obj, MUICFG_AvibeEditor_CheckWord, &setting))
    value = *(LONG *)setting;
  else
    value = CFG_AvibeEditor_CheckWord_Def;
  if(value)
    setFlag(data->flags, FLG_CheckWords);
  else
    clearFlag(data->flags, FLG_CheckWords);

  data->Flow = isFlagSet(data->flags, FLG_GlobalFlow) ? data->GlobalFlow : data->actualline->line.Flow;
  GetColor(data, data->CPos_X, data->actualline, &data->Pen);

  if(isFlagClear(data->flags, FLG_FirstInit))
  {
    setFlag(data->flags, FLG_FirstInit);
    data->NoNotify = TRUE;
    SetAttrs(obj,
      MUIA_FillArea, FALSE,
      MUIA_AvibeEditor_Flow, data->Flow,
      MUIA_AvibeEditor_Pen, data->Pen.color,
      MUIA_AvibeEditor_AreaMarked, FALSE,
      MUIA_AvibeEditor_UndoAvailable, FALSE,
      MUIA_AvibeEditor_RedoAvailable, FALSE,
      MUIA_AvibeEditor_HasChanged, FALSE,
      MUIA_AvibeEditor_ContentsChanged, FALSE,
      MUIA_AvibeEditor_MetaDataChanged, FALSE,
      TAG_DONE);
    data->NoNotify = FALSE;
  }

  UpdateStyles(data);

  if(data->slider != NULL)
  {
    if(ConfigItem(data, obj, MUICFG_AvibeEditor_Smooth, &setting))
      value = *(LONG *)setting != 0;
    else
      value = CFG_AvibeEditor_Smooth_Def;
    set(data->slider, MUIA_Prop_DoSmooth, value);
  }

  if(ConfigItem(data, obj, MUICFG_AvibeEditor_SelectPointer, &setting))
    data->selectPointer = *(LONG *)setting != 0;
  else
    data->selectPointer = CFG_AvibeEditor_SelectPointer_Def;

  if(ConfigItem(data, obj, MUICFG_AvibeEditor_InactiveCursor, &setting))
    data->inactiveCursor =  *(LONG *)setting != 0;
  else
    data->inactiveCursor = CFG_AvibeEditor_InactiveCursor_Def;

  {
    ULONG undoSteps;

    // get the saved undo size only if it was not yet set by the application
    if(data->userUndoBufferSize == FALSE)
    {
      if(ConfigItem(data, obj, MUICFG_AvibeEditor_UndoSize, &setting))
      {
        undoSteps = *(long *)setting;

        // constrain the number of undo levels only if undo is enabled
        if(undoSteps != 0)
          undoSteps = MAX(undoSteps, 20);
      }
      else
        undoSteps = CFG_AvibeEditor_UndoSize_Def;
    }
    else
      undoSteps = data->maxUndoSteps;

    ResizeUndoBuffer(data, undoSteps);
  }

  data->LookupSpawn = CFG_AvibeEditor_LookupExeType_Def;
  strlcpy(data->LookupCmd, CFG_AvibeEditor_LookupCommand_Def, sizeof(data->LookupCmd));
  // we still handle the obsolete combined setting of exe type and command
  if(ConfigItem(data, obj, MUICFG_AvibeEditor_LookupCmd, &setting))
  {
    data->LookupSpawn = (BOOL)*(ULONG *)setting;
    strlcpy(data->LookupCmd, (char *)setting+4, sizeof(data->LookupCmd));
  }
  // but we prefer the new separated settings
  if(ConfigItem(data, obj, MUICFG_AvibeEditor_LookupExeType, &setting))
  {
    data->LookupSpawn = (BOOL)*(ULONG *)setting;
  }
  if(ConfigItem(data, obj, MUICFG_AvibeEditor_LookupCommand, &setting))
  {
    strlcpy(data->LookupCmd, (char *)setting, sizeof(data->LookupCmd));
  }

  data->SuggestSpawn = CFG_AvibeEditor_SuggestExeType_Def;
  strlcpy(data->SuggestCmd, CFG_AvibeEditor_SuggestCommand_Def, sizeof(data->SuggestCmd));
  // we still handle the obsolete combined setting of exe type and command
  if(ConfigItem(data, obj, MUICFG_AvibeEditor_SuggestCmd, &setting))
  {
    data->SuggestSpawn = (BOOL)*(ULONG *)setting;
    strlcpy(data->SuggestCmd, (char *)setting+4, sizeof(data->SuggestCmd));
  }
  // but we prefer the new separated settings
  if(ConfigItem(data, obj, MUICFG_AvibeEditor_SuggestExeType, &setting))
  {
    data->SuggestSpawn = (BOOL)*(ULONG *)setting;
  }
  if(ConfigItem(data, obj, MUICFG_AvibeEditor_SuggestCommand, &setting))
  {
    strlcpy(data->SuggestCmd, (char *)setting, sizeof(data->SuggestCmd));
  }

  {
    struct te_key *userkeys;
    ULONG count = 0;
    ULONG size;

    setting = 0;
    if(loadDefaultKeys == TRUE || !ConfigItem(data, obj, MUICFG_AvibeEditor_Keybindings, &setting) || setting == 0)
      userkeys = (struct te_key *)default_keybindings;
    else
      userkeys = (struct te_key *)setting;

    while((WORD)userkeys[count].code != -1)
      count++;

    // now we calculate the memory size
    size = (count+1)*sizeof(struct te_key);

    if((data->RawkeyBindings = AllocVecPooled(data->mypool, size)) != NULL)
    {
      ULONG i;
      struct te_key *mykeys = data->RawkeyBindings;

      memcpy(mykeys, userkeys, size);

      for(i=0; i < count && (WORD)mykeys[i].code != -1; i++)
      {
        struct te_key *curKey = &mykeys[i];

        //D(DBF_STARTUP, "checking curKey[%d]: %08lx", i, curKey);

        if(curKey->code >= 500)
        {
          char RAW[4];
          char code = curKey->code-500;

          MapANSI(&code, 1, RAW, 1, NULL);

          curKey->code = RAW[0];
          curKey->qual |= RAW[1];

          if(RAW[0] == 67 && isFlagClear(curKey->qual, IEQUALIFIER_NUMERICPAD))
          {
            curKey->code = 68;
          }
        }
      }
    }
  }

  if(data->TabSize != oldTabSize)
  {
    // reimport the current text if the TAB size has changed
    ReimportText(cl, obj);
  }

  LEAVE();
}

///
/// FreeConfig()
void FreeConfig(struct IClass *cl, Object *obj)
{
  struct InstData *data = INST_DATA(cl, obj);

  ENTER();

  if(data->RawkeyBindings != NULL)
    FreeVecPooled(data->mypool, data->RawkeyBindings);

  if(data->textColor != -1)
  {
    MUI_ReleasePen(muiRenderInfo(obj), data->textColor);
    data->textColor = -1;
  }
  if(data->highlightColor != -1)
  {
    MUI_ReleasePen(muiRenderInfo(obj), data->highlightColor);
    data->highlightColor = -1;
  }
  if(data->cursorcolor != -1)
  {
    MUI_ReleasePen(muiRenderInfo(obj), data->cursorcolor);
    data->cursorcolor = -1;
  }
  if(data->markedcolor != -1)
  {
    MUI_ReleasePen(muiRenderInfo(obj), data->markedcolor);
    data->markedcolor = -1;
  }
  if(data->separatorshine != -1)
  {
    MUI_ReleasePen(muiRenderInfo(obj), data->separatorshine);
    data->separatorshine = -1;
  }
  if(data->separatorshadow != -1)
  {
    MUI_ReleasePen(muiRenderInfo(obj), data->separatorshadow);
    data->separatorshadow = -1;
  }
  if(data->inactivecolor != -1)
  {
    MUI_ReleasePen(muiRenderInfo(obj), data->inactivecolor);
    data->inactivecolor = -1;
  }
  if(data->backgroundcolor != -1)
  {
    MUI_ReleasePen(muiRenderInfo(obj), data->backgroundcolor);
    data->backgroundcolor = -1;
  }

  if(data->normalfont != NULL)
  {
    CloseFont(data->normalfont);
    data->normalfont = NULL;
  }
  if(data->fixedfont != NULL)
  {
    CloseFont(data->fixedfont);
    data->fixedfont = NULL;
  }

  // forget the previously used font
  data->font = NULL;

  if(data->BlinkSpeed == 2)
  {
    DoMethod(_app(data->object), MUIM_Application_RemInputHandler, &data->blinkhandler);
    data->BlinkSpeed = 1;
  }

  LEAVE();
}

///
