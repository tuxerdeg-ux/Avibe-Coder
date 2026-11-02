/***************************************************************************

 AvibeEditor.mcc - based on TextEditor.mcc (LGPL 2.1)

 Editing comfort: automatic indentation, bracket matching, undo groups.

***************************************************************************/

#include <string.h>

#include "private.h"
#include "Debug.h"

/*
 * Editing comfort of AvibeEditor.mcc: automatic indentation after Return and
 * the bracket partner search (MUIM_AvibeEditor_MatchBracket). The frame of a
 * bracket pair is drawn by PrintLine() (DrawBracketFrames).
 */

#define COMFORT_MAX_SCAN   300000
#define COMFORT_MAX_INDENT 255

/// AutoIndentAfterReturn()
/*---------------------------------------------------------------------*
 * Called right after Return split a line: copies the leading blanks    *
 * and tabs of the previous line to the start of the new current line.  *
 *---------------------------------------------------------------------*/
void AutoIndentAfterReturn(struct InstData *data)
{
  struct line_node *prev;

  ENTER();

  if(data->autoIndent == TRUE && HasPrevLine(data->actualline) == TRUE && data->CPos_X == 0)
  {
    char indent[COMFORT_MAX_INDENT+1];
    LONG n = 0;
    LONG max;

    prev = GetPrevLine(data->actualline);
    max = prev->line.Length - 1;   // without the line break

    while(n < max && n < COMFORT_MAX_INDENT &&
          (prev->line.Contents[n] == ' ' || prev->line.Contents[n] == '\t'))
    {
      indent[n] = prev->line.Contents[n];
      n++;
    }

    // a line ending in an opening brace starts a new level
    {
      LONG e = max;

      while(e > 0 && (prev->line.Contents[e-1] == ' ' || prev->line.Contents[e-1] == '\t'))
        e--;
      if(e > 0 && prev->line.Contents[e-1] == '{' && n < COMFORT_MAX_INDENT)
        indent[n++] = '\t';
    }

    if(n > 0)
    {
      struct marking block;

      block.enabled = TRUE;
      block.startline = data->actualline;
      block.startx = data->CPos_X;
      block.stopline = data->actualline;
      block.stopx = data->CPos_X + n;

      AddToUndoBuffer(data, ET_PASTEBLOCK, &block);
      data->CPos_X += n;
      PasteChars(data, data->CPos_X - n, data->actualline, n, indent, NULL);
    }
  }

  LEAVE();
}

///
/// mMatchBracket()
IPTR mMatchBracket(struct InstData *data, struct MUIP_AvibeEditor_MatchBracket *msg)
{
  struct line_node *line = data->actualline;
  struct line_node *oldLine[2];
  LONG oldX[2];
  LONG pos = -1;
  LONG scanned = 0;
  LONG depth = 1;
  char open = 0;
  char close = 0;
  char c = 0;
  BOOL forward = TRUE;
  BOOL found = FALSE;
  struct line_node *mline = NULL;
  LONG mx = 0;
  LONG max;

  ENTER();

  oldLine[0] = data->brLine[0];
  oldLine[1] = data->brLine[1];
  oldX[0] = data->brX[0];
  oldX[1] = data->brX[1];

  max = line->line.Length - 1;

  // the bracket under the cursor wins over the one before it
  if(data->CPos_X < max && line->line.Contents[data->CPos_X] != '\0' &&
     strchr("()[]{}", line->line.Contents[data->CPos_X]) != NULL)
    pos = data->CPos_X;
  else if(data->CPos_X > 0 && data->CPos_X - 1 < max && line->line.Contents[data->CPos_X - 1] != '\0' &&
          strchr("()[]{}", line->line.Contents[data->CPos_X - 1]) != NULL)
    pos = data->CPos_X - 1;

  if(pos >= 0)
  {
    LONG i;

    c = line->line.Contents[pos];
    switch(c)
    {
      case '(': open = '('; close = ')'; forward = TRUE;  break;
      case '[': open = '['; close = ']'; forward = TRUE;  break;
      case '{': open = '{'; close = '}'; forward = TRUE;  break;
      case ')': open = '('; close = ')'; forward = FALSE; break;
      case ']': open = '['; close = ']'; forward = FALSE; break;
      default:  open = '{'; close = '}'; forward = FALSE; break;
    }

    if(forward == TRUE)
    {
      struct line_node *l = line;

      i = pos + 1;
      while(l != NULL && found == FALSE && scanned < COMFORT_MAX_SCAN)
      {
        LONG len = l->line.Length - 1;

        for(; i < len; i++)
        {
          char ch = l->line.Contents[i];

          scanned++;
          if(ch == open)
            depth++;
          else if(ch == close && --depth == 0)
          {
            found = TRUE;
            mline = l;
            mx = i;
            break;
          }
        }

        if(found == FALSE)
        {
          l = HasNextLine(l) ? GetNextLine(l) : NULL;
          i = 0;
        }
      }
    }
    else
    {
      struct line_node *l = line;

      i = pos - 1;
      while(l != NULL && found == FALSE && scanned < COMFORT_MAX_SCAN)
      {
        for(; i >= 0; i--)
        {
          char ch = l->line.Contents[i];

          scanned++;
          if(ch == close)
            depth++;
          else if(ch == open && --depth == 0)
          {
            found = TRUE;
            mline = l;
            mx = i;
            break;
          }
        }

        if(found == FALSE)
        {
          l = HasPrevLine(l) ? GetPrevLine(l) : NULL;
          if(l != NULL)
            i = l->line.Length - 2;   // last character before the line break
        }
      }
    }
  }

  if(found == TRUE && isFlagSet(msg->flags, AVIBE_MATCH_MARK))
  {
    data->brLine[0] = line;
    data->brX[0] = pos;
    data->brLine[1] = mline;
    data->brX[1] = mx;
  }
  else
  {
    data->brLine[0] = data->brLine[1] = NULL;
    data->brX[0] = data->brX[1] = 0;
  }

  if(found == TRUE)
  {
    if(msg->x != NULL)
      *(msg->x) = mx;
    if(msg->y != NULL)
      *(msg->y) = LineNr(data, mline) - 1;
  }

  // redraw only when the frame changed
  if(oldLine[0] != data->brLine[0] || oldLine[1] != data->brLine[1] ||
     oldX[0] != data->brX[0] || oldX[1] != data->brX[1])
  {
    if(data->shown == TRUE && data->update == TRUE && isFlagClear(data->flags, FLG_Quiet))
      DumpText(data, data->visual_y, 0, data->maxlines, TRUE);
  }

  RETURN(found);
  return found;
}

///

/// mUndoGroup()
/*---------------------------------------------------------------------*
 * MUIM_AvibeEditor_UndoGroup: all undo steps stored between begin and  *
 * end are undone/redone with one Undo or Redo.                         *
 *---------------------------------------------------------------------*/
IPTR mUndoGroup(struct InstData *data, struct MUIP_AvibeEditor_UndoGroup *msg)
{
  ENTER();

  data->undoGroup = msg->begin ? TRUE : FALSE;
  data->undoGroupStarted = FALSE;

  RETURN(TRUE);
  return TRUE;
}

///
/// UndoChain()
BOOL UndoChain(struct InstData *data)
{
  BOOL ok = FALSE;
  BOOL more;

  ENTER();

  do
  {
    LONG idx = data->nextUndoStep - 1;

    more = (idx >= 0 && data->undoSteps[idx].chain == TRUE) ? TRUE : FALSE;
    if(Undo(data) == FALSE)
      break;
    ok = TRUE;
  }
  while(more == TRUE && data->nextUndoStep > 0);

  RETURN(ok);
  return ok;
}

///
/// RedoChain()
BOOL RedoChain(struct InstData *data)
{
  BOOL ok = FALSE;
  BOOL more;

  ENTER();

  do
  {
    if(Redo(data) == FALSE)
      break;
    ok = TRUE;
    more = (data->nextUndoStep < data->usedUndoSteps &&
            data->undoSteps[data->nextUndoStep].chain == TRUE) ? TRUE : FALSE;
  }
  while(more == TRUE);

  RETURN(ok);
  return ok;
}

///
