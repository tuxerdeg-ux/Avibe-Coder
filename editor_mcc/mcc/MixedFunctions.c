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

#include <graphics/gfxmacros.h>
#include <graphics/text.h>
#include <libraries/mui.h>
#include <clib/alib_protos.h>
#include <proto/graphics.h>
#include <proto/layers.h>
#include <proto/exec.h>
#include <proto/intuition.h>

#include <proto/muimaster.h>

/*************************************************************************/

#include "private.h"
#include "Debug.h"

/// AddClipping()
void AddClipping(struct InstData *data)
{
  ENTER();

  if(data->clipcount == 0)
  {
    data->cliphandle = MUI_AddClipping(muiRenderInfo(data->object), TLEFT(data), _mtop(data->object), TWIDTH(data), _mheight(data->object));
  }
  data->clipcount++;

  LEAVE();
}

///
/// RemoveClipping()
void RemoveClipping(struct InstData *data)
{
  ENTER();

  data->clipcount--;
  if(data->clipcount == 0)
  {
    MUI_RemoveClipping(muiRenderInfo(data->object), data->cliphandle);
  }

  LEAVE();
}

///
/// FreeTextMem
void FreeTextMem(struct InstData *data, struct MinList *lines)
{
  struct line_node *line;

  ENTER();

  while((line = RemFirstLine(lines)) != NULL)
  {
    Free_LineNode(data, line);
    FreeVecPooled(data->mypool, line);
  }

  InitLines(lines);

  LEAVE();
}

///
/// Init_LineNode()
/*-----------------------------------*
 * Initializes a line_node structure *
 *-----------------------------------*/
BOOL Init_LineNode(struct InstData *data, struct line_node *line, CONST_STRPTR text)
{
  BOOL success = FALSE;
  LONG textlength;
  const char *p;
  char *ctext;

  ENTER();

  textlength = 0;
  p = text;
  while(*p != '\n' && *p != '\0')
  {
    p++;
    textlength++;
  }
  // count one byte more for the trailing LF byte
  textlength++;

  // and allocate yet another additional byte for the trailing NUL byte
  if((ctext = AllocVecPooled(data->mypool, textlength+1)) != NULL)
  {
    strlcpy(ctext, text, textlength+1);

    line->flags = 0;
    line->line.Contents = ctext;
    line->line.Length = textlength;
    line->line.allocatedContents = textlength+1;
    if(data->rport != NULL)
      line->visual = VisualHeight(data, line);
    line->line.Highlight = FALSE;
    line->line.Styles = NULL;
    line->line.Colors = NULL;
    line->line.Flow = MUIV_AvibeEditor_Flow_Left;
    line->line.Separator = LNSF_None;

    success = TRUE;
  }

  RETURN(success);
  return(success);
}

///
/// Free_LineNode()
void Free_LineNode(struct InstData *data, struct line_node *line)
{
  ENTER();

  FreeVecPooled(data->mypool, line->line.Contents);
  if(line->line.Styles != NULL)
    FreeVecPooled(data->mypool, line->line.Styles);
  if(line->line.Colors != NULL)
    FreeVecPooled(data->mypool, line->line.Colors);

  LEAVE();
}

///
/// ExpandLine()
BOOL ExpandLine(struct InstData *data, struct line_node *line, LONG length)
{
  BOOL result = FALSE;
  char *newbuffer;
  LONG expandedSize;

  ENTER();

  if(line->line.allocatedContents >= 2 && line->line.Length >= line->line.allocatedContents)
  {
    E(DBF_STYLE, "line length (%ld) > allocated size (%ld)", line->line.Length, line->line.allocatedContents-1);
  }

  expandedSize = line->line.allocatedContents+40+length;

  if((newbuffer = AllocVecPooled(data->mypool, expandedSize)) != NULL)
  {
    strlcpy(newbuffer, line->line.Contents, expandedSize);
    FreeVecPooled(data->mypool, line->line.Contents);
    line->line.Contents = newbuffer;
    line->line.allocatedContents = expandedSize;
    result = TRUE;
  }

  RETURN(result);
  return result;
}

///
/// CompressLine()
BOOL CompressLine(struct InstData *data, struct line_node *line)
{
  BOOL result = FALSE;
  LONG compressedSize;

  ENTER();

  compressedSize = strlen(line->line.Contents)+1;
  if(compressedSize < line->line.allocatedContents)
  {
    char *newbuffer;

    if((newbuffer = AllocVecPooled(data->mypool, compressedSize)) != NULL)
    {
      strlcpy(newbuffer, line->line.Contents, compressedSize);
      FreeVecPooled(data->mypool, line->line.Contents);
      line->line.Contents = newbuffer;
      line->line.Length = strlen(newbuffer);
      line->line.allocatedContents = compressedSize;
      result = TRUE;
    }
  }
  else
  {
    // no compression necessary
    result = TRUE;
  }

  RETURN(result);
  return result;
}

///
/// InsertLines
void InsertLines(struct MinList *lines, struct line_node *after)
{
  struct line_node *line;

  ENTER();

  // insert all lines backwards after the given line
  // this will effectively add all lines in exactly the same order
  while((line = RemLastLine(lines)) != NULL)
  {
    InsertLine(line, after);
  }

  LEAVE();
}

///
/// LineCharsWidth()
/*-----------------------------------------------------*
 * Returns the number of chars that will fit on a line *
 *-----------------------------------------------------*/
LONG LineCharsWidth(struct InstData *data, CONST_STRPTR text)
{
  LONG c;
  LONG textlen;
  LONG width = TWIDTH(data);

  ENTER();

  textlen = text != NULL ? strlen(text)-1 : 0; // the last char is always a "\n"

  // check the innerwidth as well. But we also check if we need to
  // take care of any of the word wrapping techniques we provide
  if(width > 0 && textlen > 0 && data->WrapMode != MUIV_AvibeEditor_WrapMode_NoWrap)
  {
    struct TextExtentNew tExtend;
    ULONG fontheight = data->font ? data->font->tf_YSize : 0;

    // see how many chars of our text fit to the current innerwidth of the
    // editor
    c = TextFitNew(&data->tmprp, text, textlen, &tExtend, NULL, 1, width, fontheight, data->TabSizePixels);
    if(c >= textlen)
    {
      // if all text fits, then we have to do the calculations once more and
      // see if also the ending cursor might fit on the line
      width -= (data->CursorWidth == 6) ? TextLength(&data->tmprp, " ", 1) : data->CursorWidth;
      c = TextFitNew(&data->tmprp, text, textlen, &tExtend, NULL, 1, width, fontheight, data->TabSizePixels);
    }

    // if the user selected soft wrapping with a defined wrapborder
    // we have to check if we take that border or do the soft wrapping
    // at the innerwidth of the editor
    if(data->WrapBorder > 0 && c > data->WrapBorder && data->WrapMode == MUIV_AvibeEditor_WrapMode_SoftWrap)
      c = data->WrapBorder;

    // now we check whether all chars fit on the current innerwidth
    // or if we have to do soft word wrapping by searching for the last
    // occurance of a linear white space character
    if(c < textlen)
    {
      if(data->WrapWords)
      {
        LONG tc = c-1;

	    // search backwards for a linear whitespace (LWSP)
	    while(tc >= 0 && text[tc] != ' ' && text[tc] != '\t')
	      tc--;

        if(tc >= 0)
          c = tc+1;
      }
    }
    else
    {
      // otherwise always +1 because an ending line should always contain the cursor
      c++;
    }
  }
  else
    c = textlen+1;

  RETURN(c);
  return c;
}

///
/// VisualHeight()
/*-------------------------------------------------------*
 * Return the number of visual lines that the line fills *
 *-------------------------------------------------------*/
ULONG VisualHeight(struct InstData *data, struct line_node *line)
{
  ULONG lines = 0;

  ENTER();

  if(isFlagSet(line->flags, LNF_FOLD_HIDDEN))
    lines = 0; // hidden by a collapsed block
  else if(data->WrapMode == MUIV_AvibeEditor_WrapMode_NoWrap)
    lines = 1;
  else
  {
    ULONG c=0;
    ULONG length = strlen(line->line.Contents);

    while(c < length)
    {
      LONG d = LineCharsWidth(data, &line->line.Contents[c]);

      if(d > 0)
        c += d;
      else
        break;

      lines++;
    }
  }

  RETURN(lines);
  return(lines);
}

///
/// OffsetToLines()
/*-----------------------------------------*
 * Convert an xoffset to a number of lines *
 *-----------------------------------------*/
void OffsetToLines(struct InstData *data, LONG x, struct line_node *line, struct pos_info *pos)
{
  ENTER();

  if(data->shown == TRUE)
  {
    LONG c = 0;
    LONG d = 0;
    LONG lines = 0;

    while(c <= x)
    {
      LONG e = LineCharsWidth(data, &line->line.Contents[c]);

      d = c;

      if(e > 0)
      {
        c += e;
        lines++;
      }
      else
        break;
    }

    pos->lines = lines;
    pos->x     = x - d;
    pos->bytes = d;
    pos->extra = c;
  }
  else
  {
    pos->lines = 1;
    pos->x     = x;
    pos->bytes = 0;
    pos->extra = line->line.Length-1;
  }

  LEAVE();
}

///
/// LineNr()
LONG LineNr(struct InstData *data, struct line_node *line)
{
  LONG result = 1;
  struct line_node *actual = GetFirstLine(&data->linelist);

  ENTER();

  while(line != actual)
  {
    result++;
    actual = GetNextLine(actual);
  }

  RETURN(result);
  return(result);
}

///
/// LineNode()
struct line_node *LineNode(struct InstData *data, LONG linenr)
{
  struct line_node *actual = GetFirstLine(&data->linelist);
  struct line_node *next;

  ENTER();

  while(--linenr && (next = GetNextLine(actual)) != NULL)
  {
    actual = next;
  }

  RETURN(actual);
  return(actual);
}

///
/// SetCursor()
/*------------------*
 * Place the cursor *
 *------------------*/
void SetCursor(struct InstData *data, LONG x, struct line_node *line, BOOL Set)
{
  unsigned char chars[4] = "   \0";
  LONG line_nr;
  struct pos_info pos;
  LONG xplace;
  LONG yplace;
  LONG cursorxplace;
  LONG cursor_width;
  BOOL clipping = FALSE;
  struct RastPort *rp = data->rport;

  UWORD styles[3] = {0, 0, 0};
  struct TEColor colors[3];
  struct TEColor highlightColor;
  LONG start = 0;
  LONG stop = 0;
  LONG c;
  UWORD flow;

  if(data->rgbMode == TRUE)
  {
    highlightColor.isRGB = TRUE;
    highlightColor.color = data->highlightRGB;
  }
  else
  {
    highlightColor.isRGB = FALSE;
    highlightColor.color = data->highlightColor;
  }

  ENTER();

  if(Enabled(data) ||
     data->update == FALSE ||
     (data->scrollaction == TRUE && Set == TRUE) ||
     data->ypos != _mtop(data->object) ||
     data->shown == FALSE ||
     isFlagSet(data->flags, FLG_ReadOnly) ||
     isFlagSet(data->flags, FLG_Quiet) ||
     isFlagSet(data->flags, FLG_Ghosted))
  {
    data->cursor_shown = FALSE;

    LEAVE();
    return;
  }

  SetDefaultColor(data, &colors[0]);
  SetDefaultColor(data, &colors[1]);
  SetDefaultColor(data, &colors[2]);

  line_nr = LineToVisual(data, line) - 1;
  OffsetToLines(data, x, line, &pos);

  if(line_nr + pos.lines <= data->maxlines+1 && line_nr + pos.lines > 0)
  {
    for(c = -1; c < 2; c++)
    {
      if(x+c >= pos.bytes && x+c < pos.extra)
      {
        if(c < start)
          start = c;
        if(c > stop)
          stop = c;

        styles[c+1] = GetStyle(x+c, line);
        GetColor(data, x+c, line, &colors[c+1]);
        chars[c+1] = (line->line.Contents[x+c] != '\n') ? line->line.Contents[x+c] : ' ';
      }
    }

    // calculate the cursor width
    // if it is set to 6 then we should find out how the width of the current char is
    if(data->CursorWidth == 6)
      cursor_width = TextLengthNew(&data->tmprp, (chars[1] < ' ') ? (char *)" " : (char *)&chars[1], 1, data->TabSizePixels);
    else
      cursor_width = data->CursorWidth;

    xplace  = TLEFT(data) - data->xpos + TextLengthNew(&data->tmprp, &line->line.Contents[x-pos.x], pos.x+start, data->TabSizePixels);
    flow = FlowSpace(data, line->line.Flow, &line->line.Contents[pos.bytes]);
    xplace += flow;
    yplace  = data->ypos + (data->fontheight * (line_nr + pos.lines - 1));
    cursorxplace = xplace + TextLengthNew(&data->tmprp, &line->line.Contents[x+start], 0-start, data->TabSizePixels);

    // do not do draw operations under some contitions if in NoWrap mode
    if(data->WrapMode == MUIV_AvibeEditor_WrapMode_NoWrap)
    {
      // do not draw the cursor if it is not in the field of view (even partially)
      if(Set == TRUE && (cursorxplace < TLEFT(data) || (cursorxplace + cursor_width - 1) > _mright(data->object)))
        return;
      // do not clear the cursor it is not in the field of view (totally)
      else if(Set == FALSE && ((cursorxplace + cursor_width - 1) < TLEFT(data) || cursorxplace > _mright(data->object)))
        return;
    }

    //D(DBF_STARTUP, "xplace: %ld, yplace: %ld cplace: %ld, innerwidth: %ld width: %ld %ld", xplace, yplace, cursorxplace, TWIDTH(data), _width(data->object), TLEFT(data));

    if((data->font->tf_Flags & FPF_PROPORTIONAL) || data->WrapMode != MUIV_AvibeEditor_WrapMode_NoWrap)
    {
      clipping = TRUE;
      AddClipping(data);
    }

    if(xplace <= _mright(data->object))
    {
      // clear area near the cursor first
      DoMethod(data->object, MUIM_DrawBackground, xplace, yplace,
                                                  TextLengthNew(&data->tmprp, start == 0 ? (STRPTR)chars+1 : (STRPTR)chars, stop-start+1, data->TabSizePixels),
                                                  data->fontheight,
                                                  isFlagSet(data->flags, FLG_InVGrp) ? xplace + data->xpos - TLEFT(data) : xplace + data->xpos,
                                                  isFlagSet(data->flags, FLG_InVGrp) ? data->fontheight*(data->visual_y+line_nr+pos.lines-2) : _mtop(data->object) + data->fontheight*(data->visual_y+line_nr+pos.lines-2),
                                                  0);

      if(Set == TRUE ||
         (data->inactiveCursor == TRUE && isFlagClear(data->flags, FLG_Active) && isFlagClear(data->flags, FLG_Activated)))
      {
        SetAPen(rp, MUIPEN(data->cursorcolor));
        SetDrMd(rp, JAM2);

        // if the gadget is in inactive state we just draw a skeleton cursor instead
        if(data->inactiveCursor == TRUE && isFlagClear(data->flags, FLG_Active) && isFlagClear(data->flags, FLG_Activated))
        {
          LONG cwidth = cursor_width;

          if(data->CursorWidth != 6)
            cwidth = TextLengthNew(&data->tmprp, chars[1] < ' ' ? (char *)" " : (char *)&chars[1], 1, data->TabSizePixels);

          if(Set == TRUE || data->currentCursorState != CS_INACTIVE)
          {
            // draw a "new" skeleton cursor
            Move(rp, cursorxplace, yplace);
            Draw(rp, cursorxplace+cwidth-1, yplace);
            Draw(rp, cursorxplace+cwidth-1, yplace+data->fontheight-1);
            Draw(rp, cursorxplace, yplace+data->fontheight-1);
            Draw(rp, cursorxplace, yplace);
          }

          // remember the inactive state
          data->currentCursorState = CS_INACTIVE;
        }
        else
        {
          // draw a normal cursor
          RectFill(rp, cursorxplace, yplace, cursorxplace+cursor_width-1, yplace+data->fontheight-1);

          // remember the active state
          data->currentCursorState = CS_ACTIVE;
        }
      }
      else
      {
        // remember the off state
        data->currentCursorState = CS_OFF;
      }

      SetDrMd(rp, JAM1);
      SetFont(rp, data->font);
      Move(rp, xplace, yplace + rp->TxBaseline);

      for(c = start; c <= stop; c++)
      {
        SetColor(data, rp, &colors[1+c], line->line.Highlight, TRUE);
        if(line->line.Highlight)
          SetColor(data, rp, &highlightColor, FALSE, FALSE);
        SetSoftStyle(rp, ConvertStyle(styles[1+c]), AskSoftStyle(rp));
        TextNew(rp, (STRPTR)&chars[1+c], 1, data->TabSizePixels);
      }
      SetSoftStyle(rp, FS_NORMAL, AskSoftStyle(rp));

      /* This is really bad code!!! */
      if(line->line.Separator != LNSF_None)
      {
        LONG LeftX, LeftWidth;
        LONG RightX, RightWidth;
        LONG Y, Height;

        LeftX = TLEFT(data);
        LeftWidth = flow - data->xpos - 3;
        LeftWidth = LeftWidth < 0 ? 0 : LeftWidth;
        RightX = LeftX - data->xpos + flow + TextLengthNew(&data->tmprp, &line->line.Contents[pos.bytes], pos.extra-pos.bytes-1, data->TabSizePixels) + 3;
        RightX = RightX < LeftX ? LeftX : RightX;
        RightWidth = LeftX +TWIDTH(data) - RightX;
        Y = yplace;
        Height = isFlagSet(line->line.Separator, LNSF_Thick) ? 2 : 1;

        if(isFlagSet(line->line.Separator, LNSF_Middle))
          Y += (data->fontheight/2)-Height;
        else if(isFlagSet(line->line.Separator, LNSF_Bottom))
          Y += data->fontheight-(2*Height);

        if(isFlagSet(line->line.Separator, LNSF_StrikeThru) || line->line.Length == 1)
        {
          LeftWidth = TWIDTH(data);
        }
        else
        {
          DrawSeparator(data, rp, RightX, Y, RightWidth, Height);
        }
        DrawSeparator(data, rp, LeftX, Y, LeftWidth, Height);
      }
    }

    if(clipping)
      RemoveClipping(data);
  }

  LEAVE();
}

///
/// DumpText()
/*-----------------------------------------*
 * Dump text from buffer and out to screen *
 *-----------------------------------------*/
void DumpText(struct InstData *data, LONG visual_y, LONG line_nr, LONG lines, BOOL doublebuffer)
{
  struct pos_info pos;
  struct line_node *line;
  LONG x;
  LONG y_smoothFix = _mtop(data->object) - data->ypos;
  BOOL drawbottom;

  ENTER();

  // if the gadget height is not proportional to fontheight print one more line to be partially visible at the bottom
  if((data->maxlines * data->fontheight) < _mheight(data->object))
    lines++;

  drawbottom = (visual_y + lines - line_nr - 1) > data->totallines;

  if(data->update == TRUE && data->shown == TRUE && isFlagClear(data->flags, FLG_Quiet))
  {
    GetLine(data, visual_y, &pos);
    line = pos.line;
    x = pos.x;

    if(doublebuffer == TRUE || lines-line_nr < 3 || lines > data->maxlines)
    {
      doublebuffer = TRUE;
    }
    else
    {
      AddClipping(data);
      doublebuffer = FALSE;
    }

    if(isFlagClear(data->flags, FLG_Active) && IsEmptyContents(data) == TRUE)
    {
      PrintLine(data, x, &data->inactiveContents, 1, doublebuffer);
    }
    else
    {
      while(line != NULL && line_nr != lines)
      {
        // lines hidden by a collapsed block take no room
        if(isFlagSet(line->flags, LNF_FOLD_HIDDEN))
        {
          line = GetNextLine(line);
          x = 0;
          continue;
        }

        while(x < line->line.Length && line_nr != lines)
          x = x + PrintLine(data, x, line, ++line_nr, doublebuffer);

        line = GetNextLine(line);
        x = 0;
      }
    }

    if(drawbottom)
    {
      LONG start_y = data->ypos + (MIN((data->totallines - data->visual_y + 1), data->maxlines))*data->fontheight;

      DoMethod(data->object, MUIM_DrawBackground,
            TLEFT(data),
            start_y,
            TWIDTH(data),
            _mbottom(data->object) - start_y + 1,
            isFlagSet(data->flags, FLG_InVGrp) ? data->xpos : TLEFT(data) + data->xpos,
            isFlagSet(data->flags, FLG_InVGrp) ? start_y - _mtop(data->object) + (data->visual_y - 1)*data->fontheight + y_smoothFix : start_y + (data->visual_y - 1)*data->fontheight + y_smoothFix,
            0);

      if(isFlagSet(data->flags, FLG_Ghosted) && isFlagClear(data->flags, FLG_MUI4))
      {
        UWORD newPattern[2];

        if(((data->visual_y-1)*data->fontheight)%2 == 0)
        {
          newPattern[0] = 0x4444;
          newPattern[1] = 0x1111;
        }
        else
        {
          newPattern[0] = 0x1111;
          newPattern[1] = 0x4444;
        }
        SetDrMd(data->rport, JAM1);
        SetAPen(data->rport, _pens(data->object)[MPEN_SHADOW]);
        SetAfPt(data->rport, newPattern, 1);
        RectFill(data->rport,
              TLEFT(data),
              start_y,
              _mright(data->object),
              _mbottom(data->object));
        SetAfPt(data->rport, NULL, (UBYTE)-1);
      }
    }

    if(doublebuffer == FALSE)
      RemoveClipping(data);

    DrawGutter(data, FALSE);
  }

  LEAVE();
}

///
/// GutterWidth()
/*----------------------------------------------------------------*
 * Width in pixels of the line number gutter, 0 if there is none  *
 *----------------------------------------------------------------*/
#define GUTTER_PAD_LEFT   4
#define GUTTER_PAD_RIGHT  6   // includes the 1 pixel wide separator line

LONG GutterWidth(struct InstData *data)
{
  LONG width = 0;

  ENTER();

  // line numbers and fold symbols are only supported in NoWrap mode, where a
  // visual line is always a real line of the document
  if((data->lineNumbers == TRUE || data->folding == TRUE) && data->font != NULL && data->WrapMode == MUIV_AvibeEditor_WrapMode_NoWrap)
  {
    if(data->lineNumbers == TRUE)
    {
      LONG digits = data->lnDigits < 1 ? 1 : (data->lnDigits > 9 ? 9 : (LONG)data->lnDigits);
      LONG needed = 1;
      LONG lines = data->totallines;

      // with collapsed blocks the numbers are the real line numbers, which
      // can be higher than the number of visible lines
      if(data->foldCount > 0)
        lines = data->totallines + data->foldHidden;

      while(lines >= 10)
      {
        needed++;
        lines /= 10;
      }

      if(needed > digits)
        digits = needed;

      width = digits * data->font->tf_XSize + GUTTER_PAD_LEFT + GUTTER_PAD_RIGHT;
    }
    else
      width = GUTTER_PAD_LEFT + GUTTER_PAD_RIGHT;

    if(data->folding == TRUE)
      width += FOLD_COLUMN(data);

    // never take away the room for the text itself
    if(width + 20 > _mwidth(data->object))
      width = 0;
  }

  RETURN(width);
  return width;
}

///
/// DrawGutter()
/*----------------------------------------------------------------------*
 * Draw the line numbers of all visible lines into the gutter.          *
 * Unless force is TRUE nothing is drawn if the visible lines, their    *
 * smooth scroll offset and the number of lines are unchanged since the *
 * last drawing, so that typing does not make the gutter flicker.       *
 *----------------------------------------------------------------------*/
void DrawGutter(struct InstData *data, BOOL force)
{
  ENTER();

  if(data->gutter > 0 && data->shown == TRUE && data->rport != NULL &&
     data->update == TRUE && isFlagClear(data->flags, FLG_Quiet))
  {
    // the number of digits of the line count may have changed while typing
    // (e.g. 9999 -> 10000 lines): resize the gutter, ApplyGutter() redraws
    // everything including the gutter (GutterWidth() is stable afterwards,
    // so this cannot recurse more than once)
    if(GutterWidth(data) != data->gutter)
    {
      ApplyGutter(data);
    }
    else if(force == TRUE || data->gutterValid == FALSE ||
       (data->folding == TRUE && FoldSignature(data) != data->gutterSig) ||
       data->gutterFirst != data->visual_y ||
       data->gutterTotal != data->totallines ||
       data->gutterYpos != data->ypos)
    {
      Object *obj = data->object;
      struct RastPort *rp = data->rport;
      LONG left = _mleft(obj);
      LONG top = _mtop(obj);
      LONG height = _mheight(obj);
      LONG rows = data->maxlines;
      LONG row;
      struct line_node *fline = NULL;
      LONG fnumber = 0;
      APTR cliphandle;

      // the last line is only partially visible if the height is not
      // a multiple of the font height
      if((data->maxlines * data->fontheight) < height)
        rows++;

      cliphandle = MUI_AddClipping(muiRenderInfo(obj), left, top, data->gutter, height);

      DoMethod(obj, MUIM_DrawBackground, left, top, data->gutter, height, left, top, 0);

      SetFont(rp, data->font);
      SetDrMd(rp, JAM1);
      SetAPen(rp, _pens(obj)[MPEN_SHADOW]);

      // with folding the visible rows are not simply the lines
      // visual_y ... : walk the line list to get the real line numbers
      if(data->folding == TRUE)
      {
        struct pos_info pos;

        GetLine(data, data->visual_y, &pos);
        fline = pos.line;
        fnumber = data->foldCount > 0 ? LineNr(data, fline) : data->visual_y;
      }

      for(row = 0; row < rows; row++)
      {
        LONG number = data->visual_y + row;
        LONG foldw = data->folding == TRUE ? FOLD_COLUMN(data) : 0;
        LONG rowtop = data->ypos + row * data->fontheight;

        if(data->folding == TRUE)
        {
          if(fline == NULL)
            break;

          number = fnumber;
        }
        else if(number > data->totallines)
          break;

        if(data->lineNumbers == TRUE)
        {
          char digits[12];
          LONG length = 0;
          LONG value;
          LONG textwidth;
          LONG x;
          char text[12];
          LONG i;

          // convert the number, the digits come out in reverse order
          value = number;
          do
          {
            digits[length++] = (char)('0' + (value % 10));
            value /= 10;
          }
          while(value != 0 && length < (LONG)sizeof(digits));

          for(i = 0; i < length; i++)
            text[i] = digits[length - 1 - i];

          textwidth = TextLength(rp, text, length);
          x = left + data->gutter - GUTTER_PAD_RIGHT - foldw - textwidth;
          if(x < left)
            x = left;

          Move(rp, x, rowtop + data->font->tf_Baseline);
          Text(rp, text, length);
        }

        if(data->folding == TRUE)
        {
          LONG half = data->fontheight >= 12 ? 3 : 2;
          LONG cx = left + data->gutter - 1 - foldw/2 - 1;
          LONG cy = rowtop + data->fontheight/2;

          if(isFlagSet(fline->flags, LNF_FOLD_HEAD))
          {
            // collapsed: triangle pointing to the right
            LONG k;

            for(k = 0; k <= half; k++)
              RectFill(rp, cx-half/2+k, cy-(half-k), cx-half/2+k, cy+(half-k));
          }
          else if(IsFoldable(data, fline) == TRUE)
          {
            // expanded: triangle pointing down
            LONG k;

            for(k = 0; k <= half; k++)
              RectFill(rp, cx-(half-k), cy-half/2+k, cx+(half-k), cy-half/2+k);
          }

          // next visible line: skip the lines hidden by a collapsed block
          fline = GetNextLine(fline);
          fnumber++;
          while(fline != NULL && isFlagSet(fline->flags, LNF_FOLD_HIDDEN))
          {
            fline = GetNextLine(fline);
            fnumber++;
          }
        }
      }

      // separator between the numbers and the text
      Move(rp, left + data->gutter - 1, top);
      Draw(rp, left + data->gutter - 1, top + height - 1);

      MUI_RemoveClipping(muiRenderInfo(obj), cliphandle);

      data->gutterValid = TRUE;
      data->gutterSig = data->folding == TRUE ? FoldSignature(data) : 0;
      data->gutterFirst = data->visual_y;
      data->gutterTotal = data->totallines;
      data->gutterYpos = data->ypos;
    }
  }

  LEAVE();
}

///
/// ApplyGutter()
/*----------------------------------------------------------------------*
 * Recalculate the gutter after MUIA_AvibeEditor_LineNumbers or ..Digits *
 * were changed and redraw the object if the text area changed its width *
 *----------------------------------------------------------------------*/
void ApplyGutter(struct InstData *data)
{
  LONG oldGutter = data->gutter;

  ENTER();

  data->gutter = GutterWidth(data);
  data->gutterValid = FALSE;

  if(data->shown == TRUE && data->gutter != oldGutter)
  {
    LONG cleared = data->gutter > oldGutter ? data->gutter : oldGutter;

    // the text area has a new width: update everything that depends on it
    data->longestline = data->WrapMode == MUIV_AvibeEditor_WrapMode_NoWrap ? LongestLine(data) : TWIDTH(data);
    SetAttrs(data->object,
      MUIA_AvibeEditor_HSlider_Ent,
                (data->longestline - (LONG)(data->xpos) < TWIDTH(data)) ?
                 ((data->xpos) + TWIDTH(data)) :
                 ((TWIDTH(data) > data->longestline) ?
                   TWIDTH(data) : data->longestline),
      MUIA_AvibeEditor_HSlider_Vis, TWIDTH(data),
      TAG_DONE);

    // clear the strip that was or is the gutter, this also removes the
    // separator line below the last line of the text
    DoMethod(data->object, MUIM_DrawBackground,
             _mleft(data->object), _mtop(data->object), cleared, _mheight(data->object),
             _mleft(data->object), _mtop(data->object), 0);

    DumpText(data, data->visual_y, 0, data->maxlines, TRUE);
  }

  LEAVE();
}

///
/// ScrollUpDOwn()
void ScrollUpDown(struct InstData *data)
{
  ENTER();

  if(data->update == TRUE && isFlagClear(data->flags, FLG_Quiet) && data->shown == TRUE)
  {
    DumpText(data, data->visual_y, 0, data->maxlines, FALSE);
  }

  LEAVE();
}

///
/// GetLine()
/*----------------------------------------------*
 * Find a line and fillout a pos_info structure *
 *----------------------------------------------*/
void GetLine(struct InstData *data, LONG realline, struct pos_info *pos)
{
  struct line_node *line = GetFirstLine(&data->linelist);
  struct line_node *next;
  LONG x = 0;

  ENTER();

  while(realline > line->visual && (next = GetNextLine(line)) != NULL)
  {
    realline = realline - line->visual;
    line = next;
  }

  pos->line = line;
  pos->lines = realline;

  if(HasNextLine(line) == FALSE && realline > line->visual)
  {
    x = line->line.Length-1;
  }
  else if(realline > 0)
  {
    while(--realline)
    {
      x += LineCharsWidth(data, &line->line.Contents[x]);
    }
  }

  pos->x = x;

  LEAVE();
}

///
/// LineToVisual()
/*----------------------------*
 * Find visual line on screen *
 *----------------------------*/
LONG LineToVisual(struct InstData *data, struct line_node *line)
{
  LONG  line_nr = 2 - data->visual_y;   // Top line!
  struct line_node *tline = GetFirstLine(&data->linelist);

  ENTER();

  while(tline != line && tline != NULL)
  {
    line_nr = line_nr + tline->visual;
    tline = GetNextLine(tline);
  }

  RETURN(line_nr);
  return(line_nr);
}

///
/// CountLines
// count all lines in the list and return the number of visual lines
LONG CountLines(struct InstData *data, struct MinList *lines)
{
  LONG lineCount = 0;
  struct line_node *line;

  ENTER();

  line = GetFirstLine(lines);
  while(line != NULL)
  {
    LONG vh;

    vh = VisualHeight(data, line);
    lineCount += vh;
    line->visual = vh;
    line = GetNextLine(line);
  }

  RETURN(lineCount);
  return lineCount;
}

///
/// LongestLine()
/*----------------------------------------------------------*
 * Find the graphically longest line of the displayed lines *
 *----------------------------------------------------------*/
LONG LongestLine(struct InstData *data)
{
  struct line_node *line = GetFirstLine(&data->linelist);
  LONG line_nr = 0;
  LONG last_line;
  LONG result = 0;
  LONG cursor_width = data->CursorWidth == 6 ? TextLength(&data->tmprp, (char *)" ", 1) : data->CursorWidth;

  /* Since this function will be only used in NoWrapMode and
     in that mode line_nr's will always match the real lines
     we can find the top (real) line just by traversing the list */

  last_line = data->totallines - 1;

  /* We found the top line displayed. Now we'll traverse until the
     last displayed line meanwhile calculating their pixel lengths */
  while(line != NULL && line_nr <= last_line)
  {
    result = MAX(result, TextLengthNew(&data->tmprp, line->line.Contents, line->line.Length - 1, data->TabSizePixels));
    line = GetNextLine(line);
    line_nr++;
  }

  return(result + cursor_width);
}
///
/// ScrollIntoView()
/* ***************************************************************** /
/  Scrolls the gadget horizontally to make the cursor visible again. /
/  Do not mistake this with ScrollIntoDisplay() function!            /
/  (This function is supposed to be used only in NoWrapMode)         /
/  ******************************************************************/
void ScrollIntoView(struct InstData *data)
{
  struct line_node *line = data->actualline;
  LONG cursor_width;
  LONG xmin = 0;
  LONG xmax;

  if(isFlagClear(data->flags, FLG_HScroll))
    return;

  xmin  = TextLengthNew(&data->tmprp, line->line.Contents, data->CPos_X, data->TabSizePixels);
  xmin += FlowSpace(data, line->line.Flow, line->line.Contents);

  // calculate the cursor width
  // if it is set to 6 then we should find out how the width of the current char is
  if(data->CursorWidth == 6)
    cursor_width = TextLength(&data->tmprp, line->line.Contents[data->CPos_X] < ' ' ? (char *)" " : (char *)&line->line.Contents[data->CPos_X], 1);
  else
    cursor_width = data->CursorWidth;

  xmax = xmin + cursor_width;

  if(xmin < data->xpos)
  {
    data->xpos = xmin;
    DumpText(data, data->visual_y, 0, data->maxlines, FALSE);
  }
  else if(xmax > (data->xpos + TWIDTH(data)))
  {
    data->xpos = xmax - TWIDTH(data);
    DumpText(data, data->visual_y, 0, data->maxlines, FALSE);
  }
}

///
/// ContainsMetaData()
BOOL ContainsMetaData(struct InstData *data)
{
  struct marking newblock;
  struct line_node *startline;
  struct line_node *stopline;
  BOOL hasMetaData = FALSE;

  ENTER();

  NiceBlock(&data->blockinfo, &newblock);
  startline = newblock.startline;
  stopline  = newblock.stopline;

  if(startline->line.Colors != NULL ||
     startline->line.Styles != NULL ||
     startline->line.Flow != MUIV_AvibeEditor_Flow_Left)
  {
    hasMetaData = TRUE;
  }

  if(hasMetaData == FALSE && startline != stopline)
  {
    struct line_node *line = GetNextLine(startline);

    while(line != stopline)
    {
      if(line->line.Colors != NULL ||
         line->line.Styles != NULL ||
         line->line.Flow != MUIV_AvibeEditor_Flow_Left)
      {
        hasMetaData = TRUE;
        break;
      }

      line = GetNextLine(line);
    }
  }

  RETURN(hasMetaData);
  return hasMetaData;
}

///
/// IsEmptyContents
BOOL IsEmptyContents(struct InstData *data)
{
  BOOL empty;
  struct line_node *first;

  ENTER();

  first = GetFirstLine(&data->linelist);
  if(strcmp(first->line.Contents, "\n") != 0 || HasNextLine(first) == TRUE)
    empty = FALSE;
  else
    empty = TRUE;

  RETURN(empty);
  return empty;
}

///
