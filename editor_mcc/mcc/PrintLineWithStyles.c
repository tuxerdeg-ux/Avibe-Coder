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

#if defined(__amigaos4__)
#define __USE_CLASSIC_MINTERM__
#include <graphics/minterm.h>
#endif

#include <graphics/gfxmacros.h>
#include <graphics/rpattr.h>
#include <graphics/text.h>
#include <clib/alib_protos.h>
#include <proto/graphics.h>
#include <proto/intuition.h>

#if defined(__amigaos3__)
#include <cybergraphx/cybergraphics.h>
#include <proto/cybergraphics.h>

#ifndef RPTAG_PenMode
#define RPTAG_PenMode         0x80000080
#endif
#ifndef RPTAG_FgColor
#define RPTAG_FgColor         0x80000081
#endif
#ifndef RPTAG_BgColor
#define RPTAG_BgColor         0x80000082
#endif
#endif

#if defined(__amigaos4__)
#define COLOR_TAGS(color)     RPTAG_APenColor, (color)
#define PEN_TAGS(pen)         RPTAG_APen, (pen)
#elif defined(__amigaos3__) || defined(__AROS__)
#define COLOR_TAGS(color)     RPTAG_PenMode, FALSE, RPTAG_FgColor, (color)
#define PEN_TAGS(pen)         RPTAG_PenMode, TRUE,  RPTAG_APen, (pen)
#elif defined(__MORPHOS__)
#define COLOR_TAGS(color)     RPTAG_AlphaMode, TRUE,  RPTAG_PenMode, FALSE, RPTAG_FgColor, (color)
#define PEN_TAGS(pen)         RPTAG_AlphaMode, FALSE, RPTAG_PenMode, TRUE,  RPTAG_APen, (pen)
#endif

#include "private.h"
#include "Debug.h"

/// WritePixelArrayAlpha()
#if defined(__amigaos3__)
// custom implementation WritePixelArrayAlpha() based on ReadPixelArray() and WritePixelArray()
// WritePixelArrayAlpha() requires cybergraphics.library V45+
static LONG do_alpha(LONG a, LONG v)
{
  LONG tmp  = (a*v);
  return ((tmp<<8) + tmp + 32768)>>16;
}

static ULONG _WritePixelArrayAlpha(APTR src, ULONG srcx, ULONG srcy, ULONG srcmod, struct RastPort *rp, ULONG destx, ULONG desty, ULONG width, ULONG height, ULONG globalalpha)
{
  if(LIB_VERSION_IS_AT_LEAST(CyberGfxBase, 45, 0) == TRUE)
  {
    return WritePixelArrayAlpha(src, srcx, srcy, srcmod, rp, destx, desty, width, height, globalalpha);
  }
  else
  {
    ULONG pixels = 0;

    if(width > 0 && height > 0)
    {
      ULONG *buf;

      if((buf = AllocVec(width * height * 4, MEMF_ANY)) != NULL)
      {
        ULONG x, y;
        ULONG *spix;
        ULONG *dpix = buf;

        ReadPixelArray(buf, 0, 0, width * 4, rp, destx, desty, width, height, RECTFMT_ARGB);

        // Incorrect but cant bother with alpha channel math for now
        globalalpha = 255 - (globalalpha >> 24);

        for(y = 0; y < height; y++)
        {
          spix = (ULONG *)((char *)src + (srcy + y) * srcmod + srcx * 4);

          for(x = 0; x < width; x++)
          {
            ULONG srcpix, r, g, b;
            LONG a;

            srcpix = *spix++;

            a = (srcpix >> 24) & 0xff;
            r = (srcpix >> 16) & 0xff;
            g = (srcpix >> 8) & 0xff;
            b = (srcpix >> 0) & 0xff;

            a = a - globalalpha;

            if(a > 0)
            {
              ULONG dstpix, dest_r, dest_g, dest_b;

              dstpix = *dpix;

              dest_r = (dstpix >> 16) & 0xff;
              dest_g = (dstpix >> 8) & 0xff;
              dest_b = (dstpix >> 0) & 0xff;

              dest_r += do_alpha(a, r - dest_r);
              dest_g += do_alpha(a, g - dest_g);
              dest_b += do_alpha(a, b - dest_b);

              *dpix = 0xff000000 | dest_r << 16 | dest_g << 8 | dest_b;
            }

            dpix++;
          }
        }
        WritePixelArray(buf, 0, 0, width * 4, rp, destx, desty, width, height, RECTFMT_ARGB);
        FreeVec(buf);
        pixels = width * height;
      }
    }

    return pixels;
  }
}
#endif

///
/// reconstructAlpha()
#if defined(__amigaos3__)
static void reconstructAlpha(ULONG *pix, ULONG width, ULONG height, ULONG text, ULONG back)
{
  LONG tr = (text >> 16) & 0xff;
  LONG tg = (text >>  8) & 0xff;
  LONG tb = (text >>  0) & 0xff;
  LONG br = (back >> 16) & 0xff;
  LONG bg = (back >>  8) & 0xff;
  LONG bb = (back >>  0) & 0xff;
  // calculate the difference between text and background color
  LONG tmb_r = tr - br;
  LONG tmb_g = tg - bg;
  LONG tmb_b = tb - bb;
  ULONG i;

  ENTER();

  for(i = 0; i < width*height; i++)
  {
    ULONG p = *pix & 0x00ffffff;

    if(p == text)
    {
      // text is always opaque
      p |= 0xff000000;
    }
    else if(p != back)
    {
      // reconstruct the alpha value for all non-background pixels from the
      // difference between the current color and the background color in
      // respect to the text color
      LONG r = (p >> 16) & 0xff;
      LONG g = (p >>  8) & 0xff;
      LONG b = (p >>  0) & 0xff;
      LONG p_r = (tmb_r != 0) ? ((r - br) * 0xff) / tmb_r : 0;
      LONG p_g = (tmb_g != 0) ? ((g - bg) * 0xff) / tmb_g : 0;
      LONG p_b = (tmb_b != 0) ? ((b - bb) * 0xff) / tmb_b : 0;

      p |= (((p_r + p_g + p_b) / 3) << 24);
    }

    *pix++ = p;
  }

  LEAVE();
}
#endif

///
/// AlphaText()
#if defined(__amigaos3__)
static void AlphaText(struct InstData *data, struct MUI_RenderInfo *mri, const char *txt, LONG len, ULONG fgcolor, ULONG alpha)
{
  struct RastPort *rp = data->doublerp;
  struct TextExtent te;
  struct BitMap *bm;

  ENTER();

  TextExtent(rp, txt, len, &te);
  if((bm = AllocBitMap(te.te_Width, te.te_Height, 32, BMF_CLEAR|BMF_MINPLANES|BMF_DISPLAYABLE, rp->BitMap)) != NULL)
  {
    struct RastPort _rp;
    ULONG *pix;

    _rp = *rp;
    _rp.BitMap = bm;
    _rp.Layer = NULL;

	// prepare a completely white background
    FillPixelArray(&_rp, 0, 0, te.te_Width, te.te_Height, 0xffffffff);
    // draw the text with the desired color
    SetRGB32(&mri->mri_Screen->ViewPort, data->exclusivePen, ARGB32_TO_RED(fgcolor) << 24, ARGB32_TO_GREEN(fgcolor) << 24, ARGB32_TO_BLUE(fgcolor) << 24);
    SetRPAttrs(&_rp, PEN_TAGS(data->exclusivePen), TAG_DONE);
    Move(&_rp, 0, _rp.TxBaseline);
    Text(&_rp, txt, len);

    if((pix = AllocVec(te.te_Width * te.te_Height * sizeof(ULONG), MEMF_ANY)) != NULL)
    {
      ReadPixelArray(pix, 0, 0, te.te_Width*4, &_rp, 0, 0, te.te_Width, te.te_Height, RECTFMT_ARGB);
      reconstructAlpha(pix, te.te_Width, te.te_Height, fgcolor & 0x00ffffff, 0x00ffffff);
      _WritePixelArrayAlpha(pix, 0, 0, te.te_Width*4, rp, rp->cp_x, rp->cp_y - rp->TxBaseline, te.te_Width, te.te_Height, alpha);

      FreeVec(pix);
    }

    FreeBitMap(bm);
  }

  Move(rp, rp->cp_x + te.te_Width, rp->cp_y);

  LEAVE();
}
#endif

///
/// ConvertStyle()
ULONG ConvertStyle(UWORD style)
{
  ULONG result = FS_NORMAL;

  ENTER();

  if(isFlagSet(style, BOLD))
    setFlag(result, FSF_BOLD);
  if(isFlagSet(style, ITALIC))
    setFlag(result, FSF_ITALIC);
  if(isFlagSet(style, UNDERLINE))
    setFlag(result, FSF_UNDERLINED);

  RETURN(result);
  return(result);
}

///
/// ConvertPen()
ULONG ConvertPen(struct InstData *data, UWORD color, BOOL highlight)
{
  ULONG pen;

  ENTER();

  if(color != 0)
  {
    if(data->colormap != NULL)
      pen = data->colormap[color-1];
    else if(color <= 8)
      pen = _pens(data->object)[color-1];
    else
      pen = color-9;
  }
  else
  {
    if(highlight == TRUE)
      pen = MUIPEN(data->highlightColor);
    else
      pen = MUIPEN(data->textColor);
  }

  RETURN(pen);
  return pen;
}

///
/// DrawSeparator()
void DrawSeparator(struct InstData *data, struct RastPort *rp, LONG X, LONG Y, LONG Width, LONG Height)
{
  ENTER();

  if(data->doublerp || (Y > _top(data->object) && Y+Height < _bottom(data->object)))
  {
    if(Width > 3*Height)
    {
      SetAPen(rp, MUIPEN(data->separatorshadow));
      RectFill(rp, X, Y, X+Width-2, Y);
      RectFill(rp, X, Y, X, Y+Height);

      SetAPen(rp, MUIPEN(data->separatorshine));
      RectFill(rp, X+1, Y+Height, X+Width-1, Y+Height);
      RectFill(rp, X+Width-1, Y, X+Width-1, Y+Height);
    }
  }

  LEAVE();
}

///
/// DrawBracketFrames()
/*----------------------------------------------------------------------*
 * Frame the brackets set by MUIM_AvibeEditor_MatchBracket. "text" is   *
 * the whole line, the segment printed here starts at byte "first".     *
 *----------------------------------------------------------------------*/
static void DrawBracketFrames(struct InstData *data, struct RastPort *rp, struct line_node *line, const char *text, LONG first, LONG length, LONG penx, LONG starty, LONG dleft, LONG dright)
{
  LONG i;

  ENTER();

  for(i = 0; i < 2; i++)
  {
    LONG bx = data->brX[i];

    if(data->brLine[i] == line && bx >= first && bx < first + length)
    {
      LONG x1 = penx;
      LONG w = TextLength(rp, text+bx, 1);
      LONG y1 = starty;
      LONG y2 = starty + data->fontheight - 1;
      LONG x2;

      if(bx > first)
        x1 += TextLengthNew(rp, text+first, bx-first, data->TabSizePixels);
      x2 = x1 + (w > 1 ? w - 1 : 1);

      if(x2 >= dleft && x1 < dright)
      {
        SetAPen(rp, MUIPEN(data->cursorcolor));
        Move(rp, x1, y1);
        Draw(rp, x2, y1);
        Draw(rp, x2, y2);
        Draw(rp, x1, y2);
        Draw(rp, x1, y1);
      }
    }
  }

  LEAVE();
}

///
/// DrawWhitespace()
/*----------------------------------------------------------------------*
 * Overlay markers on a printed line segment: a dot for each space and  *
 * an arrow for each TAB (MUIA_AvibeEditor_ShowWhitespace).             *
 * "penx" is the pixel position of the first character of the segment.  *
 *----------------------------------------------------------------------*/
static void DrawWhitespace(struct InstData *data, struct RastPort *rp, const char *text, LONG length, LONG penx, LONG starty, LONG dleft, LONG dright)
{
  LONG runStart = 0;
  LONG runX = penx;
  LONG spaceWidth;
  LONG tabWidth = data->TabSizePixels;
  LONG midY;
  LONG i;

  ENTER();

  spaceWidth = TextLength(rp, " ", 1);
  if(spaceWidth < 1)
    spaceWidth = 1;

  // vertical center of the lower-case letters
  midY = starty + rp->TxBaseline - (rp->TxHeight / 4);
  if(midY < starty)
    midY = starty;

  SetAPen(rp, MUIPEN(data->separatorshadow));

  for(i = 0; i < length; i++)
  {
    char c = text[i];

    if(c != ' ' && c != '\t')
      continue;

    // add the width of the characters since the last marker
    if(i > runStart)
      runX += TextLengthNew(rp, text+runStart, i-runStart, data->TabSizePixels);
    runStart = i+1;

    // everything further right is invisible
    if(runX >= dright)
      break;

    if(c == ' ')
    {
      LONG cx = runX + spaceWidth/2;

      if(cx >= dleft && cx < dright)
        RectFill(rp, cx, midY, cx, midY);

      runX += spaceWidth;
    }
    else
    {
      // the arrow shaft with a small head, at least 4 pixels wide
      LONG x1 = runX + 1;
      LONG x2 = runX + tabWidth - 2;

      if(x2 - x1 >= 3)
      {
        LONG y1 = midY;
        LONG head = (x2 - x1 >= 6) ? 2 : 1;
        LONG xs = MAX(x1, dleft);
        LONG xe = MIN(x2, dright-1);

        if(xs <= xe)
          RectFill(rp, xs, y1, xe, y1);

        // arrow head
        if(x2 >= dleft && x2 < dright)
        {
          LONG k;

          for(k = 1; k <= head; k++)
          {
            if(x2-k >= dleft)
            {
              RectFill(rp, x2-k, y1-k, x2-k, y1-k);
              RectFill(rp, x2-k, y1+k, x2-k, y1+k);
            }
          }
        }
      }

      runX += tabWidth;
    }
  }

  LEAVE();
}

///
/// DrawFoldMarker()
/*----------------------------------------------------------------------*
 * Draw a small box with "..." behind the first line of a collapsed    *
 * block.                                                               *
 *----------------------------------------------------------------------*/
static void DrawFoldMarker(struct InstData *data, struct RastPort *rp, const char *text, LONG length, LONG penx, LONG starty, LONG dleft, LONG dright)
{
  LONG x0;
  LONG x1;
  LONG y0;
  LONG y1;
  LONG tw;

  ENTER();

  // the end-of-line character is not drawn
  if(length > 0 && text[length-1] < ' ')
    length--;

  x0 = penx + TextLengthNew(rp, text, length, data->TabSizePixels) + 6;
  tw = TextLength(rp, "...", 3);
  x1 = x0 + tw + 5;
  y0 = starty + 1;
  y1 = starty + data->fontheight - 2;

  if(x0 < dright && x1 > dleft && y1 > y0)
  {
    SetAPen(rp, MUIPEN(data->separatorshadow));
    Move(rp, x0, y0);
    Draw(rp, x1, y0);
    Draw(rp, x1, y1);
    Draw(rp, x0, y1);
    Draw(rp, x0, y0);

    Move(rp, x0+3, starty + rp->TxBaseline);
    Text(rp, "...", 3);
  }

  LEAVE();
}

///
/// PrintLine()
LONG PrintLine(struct InstData *data, LONG x, struct line_node *line, LONG line_nr, BOOL doublebuffer)
{
  STRPTR text = line->line.Contents;
  LONG length;
  struct RastPort *rp = data->doublerp;

  ENTER();

  length = LineCharsWidth(data, text+x);

  // hidden lines are not drawn
  if(isFlagSet(line->flags, LNF_FOLD_HIDDEN))
  {
    RETURN(length);
    return length;
  }

  // fall back to non-doublebuffered drawing in case we have no layered double buffer rastport
  if(rp == NULL)
    doublebuffer = FALSE;

  if(doublebuffer == FALSE)
    rp = &data->copyrp;

  if(line_nr > 0 && data->update == TRUE && isFlagClear(data->flags, FLG_Quiet) && data->rport != NULL && data->shown == TRUE)
  {
    LONG c_length = length;
    LONG startx = 0, stopx = 0;
    LONG starty = 0, xoffset = 0;
    LONG flow = 0;
    LONG maxwidth;
    struct LineStyle *styles = line->line.Styles;
    struct LineColor *colors = line->line.Colors;
    struct marking block;
    BOOL cursor = FALSE;
    struct TEColor textColor;
    struct TEColor highlightColor;
    const LONG dleft  = (doublebuffer) ? 0 : TLEFT(data);
    const LONG dright = (doublebuffer) ? TWIDTH(data) : _mright(data->object);
    LONG o_width;
    LONG pen_pos;
    LONG ws_x = 0;
    LONG ws_length = 0;

    if(data->rgbMode == TRUE)
    {
      textColor.isRGB = TRUE;
      textColor.color = data->textRGB;
      highlightColor.isRGB = TRUE;
      highlightColor.color = data->highlightRGB;
	}
	else
	{
      textColor.isRGB = FALSE;
      textColor.color = data->textColor;
      highlightColor.isRGB = FALSE;
      highlightColor.color = data->highlightColor;
	}

    if(line->line.Highlight == TRUE && x == 0 && line->line.Length == 1)
      line->line.Highlight = FALSE;

    if(doublebuffer == FALSE)
    {
      starty = data->ypos+(data->fontheight * (line_nr-1));
      xoffset = TLEFT(data) - data->xpos;
    }
    else
      xoffset -= data->xpos;

    flow = FlowSpace(data, line->line.Flow, text+x);

    if(Enabled(data))
    {
      struct line_node *blkline;

      NiceBlock(&data->blockinfo, &block);

      blkline = GetNextLine(block.startline);

      if(block.startline == block.stopline)
      {
        if(block.startline == line)
        {
          startx = block.startx;
          stopx = block.stopx;
        }
      }
      else
      {
        if(block.startline == line)
        {
          startx = block.startx;
          stopx = line->line.Length;
        }
        else
        {
          if(block.stopline == line)
          {
            stopx = block.stopx;
          }
          else
          {
            while((blkline != block.stopline) && (!stopx))
            {
              if(blkline == line)
              {
                stopx = line->line.Length;
              }
              blkline = GetNextLine(blkline);
            }
          }
        }
      }
    }

    {
      LONG blockstart = 0;
      LONG blockwidth = 0;
      struct RastPort *old = _rp(data->object);

      LONG clr_left, clr_width;

      if(startx < x+c_length && stopx > x)
      {
        if(startx > x)
          blockstart = TextLengthNew(&data->tmprp, text+x, startx-x, data->TabSizePixels);
        else
          startx = x;

        blockwidth = ((stopx >= c_length+x) ? TWIDTH(data)-(blockstart+flow) + data->xpos : TextLengthNew(&data->tmprp, text+startx, stopx-startx, data->TabSizePixels));
      }
      else if(isFlagClear(data->flags, FLG_ReadOnly) &&
              isFlagClear(data->flags, FLG_Ghosted) &&
              line == data->actualline &&
              data->CPos_X >= x &&
              data->CPos_X < x+c_length &&
              !Enabled(data) &&
              (isFlagSet(data->flags, FLG_Active) || data->inactiveCursor == TRUE))
      {
        cursor = TRUE;
        blockstart = TextLengthNew(&data->tmprp, text+x, data->CPos_X-x, data->TabSizePixels);

        // calculate the cursor width
        // if it is set to 6 then we should find out how the width of the current char is
        if(data->CursorWidth == 6)
          blockwidth = TextLengthNew(&data->tmprp, (text[data->CPos_X] < ' ') ? (char *)" " : (char *)&text[data->CPos_X], 1, data->TabSizePixels);
        else
          blockwidth = data->CursorWidth;
      }

      SetDrMd(rp, JAM1);
      _rp(data->object) = rp;

      clr_left  = dleft;
      clr_width = MIN(flow+blockstart - data->xpos, TWIDTH(data));

      if(clr_width > 0)
      {
        // clear the background first
        DoMethod(data->object, MUIM_DrawBackground, clr_left, starty,
                                                    clr_width, data->fontheight,
                                                    isFlagSet(data->flags, FLG_InVGrp) ? data->xpos : TLEFT(data) + data->xpos,
                                                    isFlagSet(data->flags, FLG_InVGrp) ? data->fontheight*(data->visual_y+line_nr-2) : _mtop(data->object)+data->fontheight * (data->visual_y+line_nr-2),
                                                    0);
      }

      if(blockwidth)
      {
        LONG color;

        // in case the gadget is in inactive state we use a different background
        // color for our selected area
        if(isFlagClear(data->flags, FLG_Active) &&
           isFlagClear(data->flags, FLG_Activated) &&
           isFlagSet(data->flags, FLG_ActiveOnClick))
        {
          color = MUIPEN(data->inactivecolor);
        }
        else
          color = MUIPEN(data->markedcolor);

        // if selectmode == 2 then a whole line should be drawn as being marked, so
        // we have to start at xoffset instead of xoffset+flow+blockstart.
        // Please note that the second part of the following "empiric" evaluation should
        // prevent that centered or right aligned lines are not correctly marked right
        // from the beginning of the line. However, it seems to be not cover 100% of all different
        // cases so that the evaluation if a line should be completely marked should be probably
        // moved elsewhere in future.
        if(data->selectmode == 2 ||
           (flow && data->selectmode != 1 && startx-x == 0 && cursor == FALSE &&
            ((data->blockinfo.startline != data->blockinfo.stopline) || x > 0)))
        {
          LONG left  = MIN(MAX(xoffset, dleft), dright);
          LONG right = MIN(dright, xoffset+flow+blockwidth-1);

          SetAPen(rp, color);
          if (left < dright || right > dleft)
            RectFill(rp, left, starty, right, starty+data->fontheight-1);
        }
        else
        {
          LONG left  = MIN(MAX(xoffset+flow+blockstart, dleft), dright);
          LONG right = MIN(dright, xoffset+flow+blockstart+blockwidth-1);

          SetAPen(rp, cursor ? MUIPEN(data->cursorcolor) : color);
          if(left < dright || right > dleft)
          {
            RectFill(rp, left, starty, right, starty+data->fontheight-1);

            // if the gadget is in inactive state we just draw a skeleton cursor instead
            if(cursor == TRUE &&
               isFlagClear(data->flags, FLG_Active) &&
               isFlagClear(data->flags, FLG_Activated))
            {
              DoMethod(data->object, MUIM_DrawBackground, left+1, starty+1,
                                                          blockwidth-2, data->fontheight-2,
                                                          isFlagSet(data->flags, FLG_InVGrp) ? data->xpos + 1 : TLEFT(data) + data->xpos + 1,
                                                          isFlagSet(data->flags, FLG_InVGrp) ? data->fontheight*(data->visual_y+line_nr-2) + 1 : _mtop(data->object)+data->fontheight * (data->visual_y+line_nr-2) + 1,
                                                          0);
            }
          }
        }
      }

      {
        LONG x_start = MAX(dleft, (blockwidth ? xoffset+blockstart+blockwidth+flow : xoffset+blockstart+blockwidth));
        LONG y_start = starty;
        LONG x_width = dright - x_start + 1;
        LONG y_width = data->fontheight;
        LONG x_ptrn = (blockwidth && x_start != dleft) ? (blockstart+blockwidth+flow) : data->xpos;
        LONG y_ptrn = data->fontheight*(data->visual_y+line_nr-2);

        if(isFlagClear(data->flags, FLG_InVGrp))
        {
          x_ptrn += TLEFT(data);
          y_ptrn += _mtop(data->object);
        }
        if(x_start < dright)
          DoMethod(data->object, MUIM_DrawBackground, x_start, y_start, x_width, y_width, x_ptrn, y_ptrn, 0);
      }
      _rp(data->object) = old;
    }

    if(doublebuffer == FALSE)
      AddClipping(data);

    SetColor(data, rp, line->line.Highlight ? &highlightColor : &textColor, FALSE, FALSE);

    pen_pos  = xoffset + flow;
    o_width  = (flow > data->xpos ? 0 : data->xpos - flow);
    maxwidth = data->WrapMode == MUIV_AvibeEditor_WrapMode_NoWrap ?
              (MIN((TWIDTH(data) + data->xpos - flow + rp->TxHeight), TextLengthNew(rp, text+x, c_length, data->TabSizePixels))) + 1 :
                    TWIDTH(data) - flow;

    ws_x = x;
    ws_length = c_length;

    while(c_length > 0)
    {
      LONG p_length = c_length;
      struct TextExtentNew te;
      #if defined(__amigaos3__)
      BOOL alpha = FALSE;
      #endif

      SetSoftStyle(rp, ConvertStyle(GetStyle(x, line)), AskSoftStyle(rp));
      if(styles != NULL)
      {
        while(styles->column-1 <= x)
          styles++;

        if(styles->column-x-1 < p_length)
          p_length = styles->column-x-1;
      }

      if(colors != NULL)
      {
        while(colors->column-1 <= x)
        {
          #if defined(__amigaos3__)
          alpha = (isFlagSet(data->flags, FLG_Truecolor) && IsRGBColor(&colors->color) == TRUE && HasAlphaChannel(&colors->color) == TRUE);
          #endif

          SetColor(data, rp, &colors->color, line->line.Highlight, TRUE);
          colors++;
        }

        if(colors->column-x-1 < p_length)
          p_length = colors->column-x-1;
      }

/*      if(stopx)
      {
        if((startx > x) && (startx-x < p_length))
        {
          p_length = startx-x;
          SetAPen(rp, 3);
        }
        else
        {
          if((stopx > x) && (stopx-x < p_length))
          {
            p_length = stopx-x;
            SetAPen(rp, 4);
          }
          else
            SetAPen(rp, line->color ? MUIPEN(data->highlightcolor) : MUIPEN(data->textcolor));
        }
      }
*/
      {
        ULONG o_chars = 0;
        LONG o_length = 0;

        // calculate how many chars will be ommited from start because of xpos
        if(o_width && pen_pos < dleft)
        {
          o_chars   = TextFitNew(rp, text+x, p_length, &te, NULL, 1, o_width, data->fontheight, data->TabSizePixels);
          o_length  = te.te_Width;
          o_width  -= o_length;
          maxwidth -= o_length;
          pen_pos  += o_length;
        }

        // set the rastport pen pos to appropriate coordinates
        Move(rp, pen_pos, starty+rp->TxBaseline);

        // check if there is space left to print some text
        if(maxwidth > 0)
        {
          // calculate how many characters really fit in the remaining space
          ULONG fitting = TextFitNew(rp, text+x+o_chars, p_length - o_chars, &te, NULL, 1, maxwidth, data->fontheight, data->TabSizePixels);

          if(fitting > 0)
          {
            if(text[x+o_chars+fitting-1] < ' ')
            {
              #if defined(__amigaos3__)
              if(alpha == TRUE)
                AlphaText(data, muiRenderInfo(data->object), text+x+o_chars, fitting-1, 0x00000000, 0x80000000);
              else
              #endif
              TextNew(rp, text+x+o_chars, fitting-1, data->TabSizePixels);
            }
            else
            {
              #if defined(__amigaos3__)
              if(alpha == TRUE)
                AlphaText(data, muiRenderInfo(data->object), text+x+o_chars, fitting, 0x00000000, 0x80000000);
              else
              #endif
              TextNew(rp, text+x+o_chars, fitting, data->TabSizePixels);
            }

            // immediately bail out if end of line is reached
            if(p_length +1 == length)
            {
              pen_pos += te.te_Width;
              x += p_length;

              break;
            }

            pen_pos += te.te_Width;
          }

          // adjust the available horizontal pixel space
          maxwidth = fitting < (p_length - o_chars) ? 0 : maxwidth - te.te_Width;
        }

        // add the length calculated before no matter how many character really fitted
        x += p_length;
        c_length -= p_length;
      }
    }
    SetSoftStyle(rp, FS_NORMAL, AskSoftStyle(rp));

    if(data->showWhitespace == TRUE && ws_length > 0)
      DrawWhitespace(data, rp, text+ws_x, ws_length, xoffset + flow, starty, dleft, dright);

    if((line == data->brLine[0] || line == data->brLine[1]) && ws_length > 0)
      DrawBracketFrames(data, rp, line, text, ws_x, ws_length, xoffset + flow, starty, dleft, dright);

    if(data->folding == TRUE && isFlagSet(line->flags, LNF_FOLD_HEAD) && ws_length > 0)
      DrawFoldMarker(data, rp, text+ws_x, ws_length, xoffset + flow, starty, dleft, dright);

    if(line->line.Separator != LNSF_None)
    {
      LONG LeftX, LeftWidth;
      LONG RightX, RightWidth;
      LONG Y, Height;

      LeftX = dleft;
      LeftWidth = flow - data->xpos - 3;
      LeftWidth = LeftWidth < 0 ? 0 : LeftWidth;
      RightX = pen_pos + 3;
      RightX = RightX < dleft ? dleft : RightX;
      RightWidth = dright > RightX ? dright - RightX : TWIDTH(data);
      Y = starty;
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


    if(isFlagSet(data->flags, FLG_Ghosted) && isFlagClear(data->flags, FLG_MUI4))
    {
      UWORD newPattern[] = {0x1111, 0x4444};

      if(doublebuffer == TRUE)
      {
        ULONG ptrn1 = 0x11111111UL;
        ULONG ptrn2 = 0x44444444UL;

        ptrn1 = ptrn1>>((TLEFT(data)-xoffset)%16);
        ptrn2 = ptrn2>>((TLEFT(data)-xoffset)%16);

        if((data->fontheight*(data->visual_y+line_nr-2))%2 == 0)
        {
          newPattern[0] = ptrn2;
          newPattern[1] = ptrn1;
        }
        else
        {
          newPattern[0] = ptrn1;
          newPattern[1] = ptrn2;
        }
      }
      else
      {
        if((data->fontheight*(data->visual_y-1))%2 == 0)
        {
          newPattern[0] = 0x4444;
          newPattern[1] = 0x1111;
        }
      }

      SetDrMd(rp, JAM1);
      SetAPen(rp, _pens(data->object)[MPEN_SHADOW]);
      SetAfPt(rp, newPattern, 1);
      RectFill(rp, xoffset, starty, xoffset+TWIDTH(data)-1, starty+data->fontheight-1);
      SetAfPt(rp, NULL, (UBYTE)-1);
    }

    if(doublebuffer == FALSE)
      RemoveClipping(data);
    else
    {
      if(line_nr == 1)
      {
        BltBitMapRastPort(rp->BitMap, 0, _mtop(data->object)-data->ypos, data->rport, TLEFT(data), _mtop(data->object)+(data->fontheight * (line_nr-1)), TWIDTH(data), data->fontheight-(_mtop(data->object)-data->ypos), (ABC|ABNC));
      }
      else
      {

        if(data->ypos+(data->fontheight * line_nr) > _mbottom(data->object))
        {
          BltBitMapRastPort(rp->BitMap, 0, 0, data->rport, TLEFT(data), data->ypos+(data->fontheight * (line_nr-1)), TWIDTH(data), _mbottom(data->object) - data->ypos - (data->fontheight * (line_nr-1))+1, (ABC|ABNC));
        }
        else
        {
          BltBitMapRastPort(rp->BitMap, 0, 0, data->rport, TLEFT(data), data->ypos+(data->fontheight * (line_nr-1)), TWIDTH(data), data->fontheight, (ABC|ABNC));
        }
      }
    }
  }

  if(data->WrapMode == MUIV_AvibeEditor_WrapMode_NoWrap)
    length = line->line.Length;

  RETURN(length);
  return(length);
}

///
/// SetColor
void SetColor(struct InstData *data, struct RastPort *rp, const struct TEColor *c, BOOL highlight, BOOL convert)
{
  ENTER();

  if(IsRGBColor(c) == TRUE)
  {
    if(isFlagSet(data->flags, FLG_Truecolor))
    {
      if(data->exclusivePen != -1)
      {
        // set the appropriate RGB color for the exclusive pen and use it
        SetRGB32(&_screen(data->object)->ViewPort, data->exclusivePen, (c->color & 0xff0000) << 8, (c->color & 0x00ff00) << 16, (c->color & 0x0000ff) << 24);
        SetRPAttrs(rp,
          PEN_TAGS(data->exclusivePen),
          TAG_DONE);
      }
      else
      {
        // we can use RGB colors directly
        SetRPAttrs(rp,
          COLOR_TAGS(c->color),
          TAG_DONE);
      }
    }
    else
    {
      // fall back to the standard foreground color
      SetRPAttrs(rp,
        PEN_TAGS(convert == TRUE ? ConvertPen(data, 1, highlight) : 1),
        TAG_DONE);
    }
  }
  else
  {
    SetRPAttrs(rp,
      PEN_TAGS(convert == TRUE ? ConvertPen(data, MUIPEN(c->color), highlight) : MUIPEN(c->color)),
      TAG_DONE);
  }

  LEAVE();
}

///
