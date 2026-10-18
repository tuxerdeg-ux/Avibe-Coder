/***************************************************************************

 AvibeEditor.mcc - based on TextEditor.mcc (LGPL 2.1)

 Code folding (MUIA_AvibeEditor_Folding): blocks of lines can be collapsed
 so that only their first line stays visible. Hidden lines get visual = 0
 (see VisualHeight()), so drawing, scrolling and the slider simply skip
 them. The text itself is never changed. See editor_mcc/FOLDING-KONZEPT.md.

***************************************************************************/

#include <string.h>

#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>

#include "private.h"
#include "Debug.h"

#define FOLD_MARKER_NONE   0
#define FOLD_MARKER_BEGIN  1
#define FOLD_MARKER_END    2

/// IsWordChar()
static BOOL IsWordChar(char c)
{
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

///
/// MarkerKind()
/*------------------------------------------------------------------*
 * Is the line a region marker comment? Comment starter (double     *
 * slash, slash-star or hash) followed by "region" or "endregion".  *
 *------------------------------------------------------------------*/
static LONG MarkerKind(const char *text)
{
  const char *p = text;

  while(*p == ' ' || *p == '\t')
    p++;

  if(p[0] == '/' && (p[1] == '/' || p[1] == '*'))
    p += 2;
  else if(p[0] == '#')
    p += 1;
  else
    return FOLD_MARKER_NONE;

  while(*p == ' ' || *p == '\t')
    p++;

  if(strncmp(p, "endregion", 9) == 0 && IsWordChar(p[9]) == FALSE)
    return FOLD_MARKER_END;

  if(strncmp(p, "region", 6) == 0 && IsWordChar(p[6]) == FALSE)
    return FOLD_MARKER_BEGIN;

  return FOLD_MARKER_NONE;
}

///
/// BraceDepth()
/*--------------------------------------------------------------------*
 * Brace depth after the line, starting with the given depth. Braces  *
 * in strings, character literals and comments are ignored (comments  *
 * spanning several lines are not tracked).                           *
 *--------------------------------------------------------------------*/
static LONG BraceDepth(const char *text, LONG depth)
{
  const char *p = text;

  while(*p != '\0')
  {
    char c = *p;

    if(c == '/' && p[1] == '/')
      break;

    if(c == '/' && p[1] == '*')
    {
      p += 2;
      while(*p != '\0' && !(p[0] == '*' && p[1] == '/'))
        p++;
      if(*p == '\0')
        break;
      p += 2;
      continue;
    }

    if(c == '"' || c == '\'')
    {
      char quote = c;

      p++;
      while(*p != '\0' && *p != quote && *p != '\n')
      {
        if(*p == '\\' && p[1] != '\0')
          p++;
        p++;
      }
      if(*p == quote)
        p++;
      continue;
    }

    if(c == '{')
      depth++;
    else if(c == '}' && depth > 0)
      depth--;

    p++;
  }

  return depth;
}

///
/// IndentOf()
/*--------------------------------------------------------------------*
 * Indentation of a line in columns (tab = 8 columns), -1 for a blank *
 * line (only white space).                                           *
 *--------------------------------------------------------------------*/
static LONG IndentOf(const char *text)
{
  LONG col = 0;

  while(*text == ' ' || *text == '\t')
  {
    if(*text == '\t')
      col = (col + 8) & ~7;
    else
      col++;
    text++;
  }

  if(*text == '\0' || *text == '\n' || *text == '\r')
    col = -1;

  return col;
}

///
/// EndsLikeContinuation()
// a line ending in ';' or ',' is a statement or list item, never a block header
static BOOL EndsLikeContinuation(const char *text)
{
  const char *end = text + strlen(text);

  while(end > text && (end[-1] == '\n' || end[-1] == '\r' || end[-1] == ' ' || end[-1] == '\t'))
    end--;

  return (end > text && (end[-1] == ';' || end[-1] == ',')) ? TRUE : FALSE;
}

///
/// IndentFoldable()
// a non blank line is a header if the next non blank line is indented deeper
// (only a few blank lines are skipped to keep drawing fast)
static BOOL IndentFoldable(struct line_node *line)
{
  BOOL result = FALSE;
  LONG indent = IndentOf(line->line.Contents);

  if(indent >= 0 && EndsLikeContinuation(line->line.Contents) == FALSE)
  {
    struct line_node *next = line;
    LONG i;

    for(i = 0; i < 16; i++)
    {
      LONG nextIndent;

      next = GetNextLine(next);
      if(next == NULL)
        break;

      nextIndent = IndentOf(next->line.Contents);
      if(nextIndent >= 0)
      {
        result = (nextIndent > indent) ? TRUE : FALSE;
        break;
      }
    }
  }

  return result;
}

///
/// IsFoldable()
/*-------------------------------------------------------------------*
 * Quick check whether a visible line starts a foldable block. The   *
 * matching end is only searched when the block is really folded.    *
 *-------------------------------------------------------------------*/
BOOL IsFoldable(struct InstData *data, struct line_node *line)
{
  BOOL result = FALSE;

  ENTER();

  if(data->folding == TRUE && line != NULL && isFlagClear(line->flags, LNF_FOLD_HIDDEN))
  {
    if(MarkerKind(line->line.Contents) == FOLD_MARKER_BEGIN)
      result = TRUE;
    else if(BraceDepth(line->line.Contents, 0) > 0)
      result = TRUE;
    else
      result = IndentFoldable(line);
  }

  RETURN(result);
  return result;
}

///
/// FoldRange()
/*---------------------------------------------------------------------*
 * Number of lines that are hidden after the header line, 0 if the     *
 * header has no (matching) end. The last line of the document always  *
 * stays visible.                                                      *
 *---------------------------------------------------------------------*/
static LONG FoldRange(struct line_node *header)
{
  struct line_node *line = NULL;
  LONG count = 0;
  BOOL found = FALSE;

  ENTER();

  if(MarkerKind(header->line.Contents) == FOLD_MARKER_BEGIN)
  {
    LONG depth = 1;

    for(line = GetNextLine(header); line != NULL; line = GetNextLine(line))
    {
      LONG kind = MarkerKind(line->line.Contents);

      count++;
      if(kind == FOLD_MARKER_BEGIN)
        depth++;
      else if(kind == FOLD_MARKER_END && --depth == 0)
      {
        found = TRUE;
        break;
      }
    }
  }
  else
  {
    LONG depth = BraceDepth(header->line.Contents, 0);

    if(depth > 0)
    {
      for(line = GetNextLine(header); line != NULL; line = GetNextLine(line))
      {
        count++;
        depth = BraceDepth(line->line.Contents, depth);
        if(depth <= 0)
        {
          found = TRUE;
          break;
        }
      }
    }
  }

  if(found == FALSE)
  {
    // no marker or brace block: use the indentation
    LONG indent = IndentOf(header->line.Contents);

    count = 0;
    line = NULL;

    if(indent >= 0 && EndsLikeContinuation(header->line.Contents) == FALSE)
    {
      struct line_node *l;
      LONG n = 0;

      for(l = GetNextLine(header); l != NULL; l = GetNextLine(l))
      {
        LONG li = IndentOf(l->line.Contents);

        n++;
        if(li < 0)
          continue; // blank lines belong to the block if more text follows
        if(li <= indent)
          break;

        count = n;
        line = l;
      }
    }

    if(count > 0)
      found = TRUE;
  }

  if(found == FALSE)
    count = 0;
  else if(line != NULL && GetNextLine(line) == NULL)
    count--; // keep the last line of the document visible

  RETURN(count);
  return count;
}

///
/// FoldRefresh()
/*-------------------------------------------------------------------*
 * Update the line count and redraw after folds have been changed.   *
 * The slider is updated by the dispatcher because totallines and/or *
 * visual_y change.                                                  *
 *-------------------------------------------------------------------*/
static void FoldRefresh(struct InstData *data)
{
  ENTER();

  data->totallines = CountLines(data, &data->linelist);

  if(data->visual_y > data->totallines - data->maxlines + 1)
    data->visual_y = data->totallines - data->maxlines + 1;
  if(data->visual_y < 1)
    data->visual_y = 1;

  data->gutterValid = FALSE;

  if(data->shown == TRUE && data->update == TRUE && isFlagClear(data->flags, FLG_Quiet))
  {
    DumpText(data, data->visual_y, 0, data->maxlines, TRUE);
    SetCursor(data, data->CPos_X, data->actualline, TRUE);
  }

  LEAVE();
}

///
/// FoldPrepare()
// remove selection and cursor from the display before lines are hidden
static void FoldPrepare(struct InstData *data)
{
  ENTER();

  SetCursor(data, data->CPos_X, data->actualline, FALSE);

  if(data->blockinfo.enabled == TRUE)
  {
    data->blockinfo.enabled = FALSE;
    MarkText(data, data->blockinfo.startx, data->blockinfo.startline, data->blockinfo.stopx, data->blockinfo.stopline);
  }

  LEAVE();
}

///
/// FoldBlock()
// hide the given number of lines after the header, no redraw
static void FoldBlock(struct InstData *data, struct line_node *header, LONG count)
{
  struct line_node *line = header;
  LONG i;

  ENTER();

  for(i = 0; i < count; i++)
  {
    line = GetNextLine(line);

    // folds inside the block are merged into this one
    if(isFlagSet(line->flags, LNF_FOLD_HEAD))
    {
      clearFlag(line->flags, LNF_FOLD_HEAD);
      data->foldCount--;
    }
    if(isFlagClear(line->flags, LNF_FOLD_HIDDEN))
    {
      setFlag(line->flags, LNF_FOLD_HIDDEN);
      data->foldHidden++;
    }
  }

  setFlag(header->flags, LNF_FOLD_HEAD);
  data->foldCount++;

  // the cursor must not stay in a hidden line
  if(isFlagSet(data->actualline->flags, LNF_FOLD_HIDDEN))
  {
    data->actualline = header;
    if(data->CPos_X > header->line.Length - 1)
      data->CPos_X = header->line.Length - 1;
    data->pixel_x = 0;
  }

  LEAVE();
}

///
/// FoldAt()
BOOL FoldAt(struct InstData *data, struct line_node *header)
{
  BOOL result = FALSE;
  LONG count;

  ENTER();

  if(data->folding == TRUE && header != NULL && isFlagClear(header->flags, LNF_FOLD_HIDDEN | LNF_FOLD_HEAD) &&
     (count = FoldRange(header)) > 0)
  {
    FoldPrepare(data);
    FoldBlock(data, header, count);
    FoldRefresh(data);
    result = TRUE;
  }

  RETURN(result);
  return result;
}

///
/// FoldAll()
/*----------------------------------------------------------------------*
 * Collapse all blocks on the outermost level (inner blocks are merged  *
 * into the outer one). One redraw at the end.                          *
 *----------------------------------------------------------------------*/
IPTR FoldAll(struct InstData *data)
{
  BOOL changed = FALSE;

  ENTER();

  if(data->folding == TRUE)
  {
    struct line_node *line;

    FoldPrepare(data);

    line = GetFirstLine(&data->linelist);
    while(line != NULL)
    {
      LONG count;

      if(isFlagClear(line->flags, LNF_FOLD_HIDDEN | LNF_FOLD_HEAD) && IsFoldable(data, line) == TRUE &&
         (count = FoldRange(line)) > 0)
      {
        FoldBlock(data, line, count);
        changed = TRUE;

        // continue behind the block
        while(count-- > 0)
          line = GetNextLine(line);
      }

      line = GetNextLine(line);
    }

    FoldRefresh(data);
  }

  RETURN(changed);
  return changed;
}

///
/// UnfoldAt()
BOOL UnfoldAt(struct InstData *data, struct line_node *header)
{
  BOOL result = FALSE;

  ENTER();

  if(header != NULL && isFlagSet(header->flags, LNF_FOLD_HEAD))
  {
    struct line_node *line;

    FoldPrepare(data);

    for(line = GetNextLine(header); line != NULL && isFlagSet(line->flags, LNF_FOLD_HIDDEN); line = GetNextLine(line))
    {
      clearFlag(line->flags, LNF_FOLD_HIDDEN);
      if(data->foldHidden > 0)
        data->foldHidden--;
    }

    clearFlag(header->flags, LNF_FOLD_HEAD);
    if(data->foldCount > 0)
      data->foldCount--;

    FoldRefresh(data);
    result = TRUE;
  }

  RETURN(result);
  return result;
}

///
/// UnfoldAll()
/*-----------------------------------------------------------------*
 * Show all lines again. Called before every change of the text, so *
 * the fast path (nothing folded) must stay cheap.                  *
 *-----------------------------------------------------------------*/
void UnfoldAll(struct InstData *data)
{
  ENTER();

  if(data->foldCount > 0)
  {
    struct line_node *line;

    FoldPrepare(data);

    for(line = GetFirstLine(&data->linelist); line != NULL; line = GetNextLine(line))
      clearFlag(line->flags, LNF_FOLD_HEAD | LNF_FOLD_HIDDEN);

    data->foldCount = 0;
    data->foldHidden = 0;
    FoldRefresh(data);
  }

  LEAVE();
}

///
/// mUnfoldAll()
IPTR mUnfoldAll(struct InstData *data)
{
  ENTER();

  UnfoldAll(data);

  RETURN(TRUE);
  return TRUE;
}

///
/// ToggleFoldAtRow()
// fold or unfold the line in the given visible row (0 = first visible row)
BOOL ToggleFoldAtRow(struct InstData *data, LONG row)
{
  BOOL result = FALSE;

  ENTER();

  if(data->folding == TRUE && row >= 0 && data->visual_y + row <= data->totallines)
  {
    struct pos_info pos;

    GetLine(data, data->visual_y + row, &pos);

    if(isFlagSet(pos.line->flags, LNF_FOLD_HEAD))
      result = UnfoldAt(data, pos.line);
    else
      result = FoldAt(data, pos.line);
  }

  RETURN(result);
  return result;
}

///
/// FoldFixCursor()
/*----------------------------------------------------------------------*
 * Called after cursor movements: if the cursor ended up in a hidden    *
 * line, move it to the first visible line after the hidden block (when *
 * moving down) or to the header line (when moving up).                 *
 *----------------------------------------------------------------------*/
void FoldFixCursor(struct InstData *data, struct line_node *oldline)
{
  ENTER();

  if(data->foldCount > 0 && isFlagSet(data->actualline->flags, LNF_FOLD_HIDDEN))
  {
    struct line_node *header = data->actualline;
    struct line_node *after;
    BOOL movedDown;

    // header line = last visible line in front of the hidden block
    while(header != NULL && isFlagSet(header->flags, LNF_FOLD_HIDDEN))
      header = GetPrevLine(header);

    after = data->actualline;
    while(after != NULL && isFlagSet(after->flags, LNF_FOLD_HIDDEN))
      after = GetNextLine(after);

    // we came from above if the old line is the header or in front of it
    movedDown = FALSE;
    if(header != NULL)
    {
      struct line_node *l;

      for(l = header; l != NULL; l = GetPrevLine(l))
      {
        if(l == oldline)
        {
          movedDown = TRUE;
          break;
        }
      }
    }

    if(movedDown == TRUE && after != NULL)
      data->actualline = after;
    else if(header != NULL)
      data->actualline = header;
    else if(after != NULL)
      data->actualline = after;

    if(data->CPos_X > data->actualline->line.Length - 1)
      data->CPos_X = data->actualline->line.Length - 1;
    data->pixel_x = 0;
  }

  LEAVE();
}

///
/// FoldPrevVisible()
// previous line that is not hidden by a collapsed block
struct line_node *FoldPrevVisible(struct line_node *line)
{
  struct line_node *prev = GetPrevLine(line);

  while(prev != NULL && isFlagSet(prev->flags, LNF_FOLD_HIDDEN))
    prev = GetPrevLine(prev);

  return prev;
}

///
/// FoldNextVisible()
// next line that is not hidden by a collapsed block
struct line_node *FoldNextVisible(struct line_node *line)
{
  struct line_node *next = GetNextLine(line);

  while(next != NULL && isFlagSet(next->flags, LNF_FOLD_HIDDEN))
    next = GetNextLine(next);

  return next;
}

///
/// FoldRevealLine()
/*----------------------------------------------------------------------*
 * Make sure the line is visible: if it is hidden by a collapsed block, *
 * the block is expanded. Call this before the cursor or a selection is *
 * moved to the line (search, bookmarks, set cursor position).          *
 *----------------------------------------------------------------------*/
BOOL FoldRevealLine(struct InstData *data, struct line_node *line)
{
  BOOL revealed = FALSE;

  ENTER();

  if(data->foldCount > 0 && line != NULL && isFlagSet(line->flags, LNF_FOLD_HIDDEN))
  {
    struct line_node *header = line;

    // the header is the visible line in front of the hidden block
    while(header != NULL && isFlagSet(header->flags, LNF_FOLD_HIDDEN))
      header = GetPrevLine(header);

    if(header != NULL)
      revealed = UnfoldAt(data, header);

    // fall back: should the flags ever be inconsistent, show everything
    if(revealed == FALSE && isFlagSet(line->flags, LNF_FOLD_HIDDEN))
    {
      UnfoldAll(data);
      revealed = TRUE;
    }
  }

  RETURN(revealed);
  return revealed;
}

///
/// FoldEditGuard()
/*----------------------------------------------------------------------*
 * Called before text is changed. Typing in a line far away from a      *
 * collapsed block keeps the folds. If the change could touch a hidden  *
 * block (cursor in a collapsed header, a neighbour of a collapsed      *
 * block, a selection that contains or touches one) or if force is      *
 * TRUE (paste, undo, ...), all folds are expanded first, because the   *
 * hidden lines would otherwise get out of step with their headers.     *
 *----------------------------------------------------------------------*/
void FoldEditGuard(struct InstData *data, BOOL force)
{
  ENTER();

  if(data->foldCount > 0)
  {
    struct line_node *first = data->actualline;
    struct line_node *last = data->actualline;
    BOOL unfold = force;

    // with a selection the whole selected range is affected
    if(unfold == FALSE && data->blockinfo.enabled == TRUE)
    {
      struct marking block;

      NiceBlock(&data->blockinfo, &block);
      first = block.startline;
      last = block.stopline;
    }

    if(unfold == FALSE)
    {
      struct line_node *prev = GetPrevLine(first);
      struct line_node *next = GetNextLine(last);
      struct line_node *line;

      // neighbours of the changed range
      if((prev != NULL && isFlagClear(prev->flags, LNF_FOLD_HEAD | LNF_FOLD_HIDDEN) == FALSE) ||
         (next != NULL && isFlagClear(next->flags, LNF_FOLD_HEAD | LNF_FOLD_HIDDEN) == FALSE))
      {
        unfold = TRUE;
      }

      // the changed range itself
      for(line = first; unfold == FALSE && line != NULL; line = GetNextLine(line))
      {
        if(isFlagClear(line->flags, LNF_FOLD_HEAD | LNF_FOLD_HIDDEN) == FALSE)
          unfold = TRUE;

        if(line == last)
          break;
      }
    }

    if(unfold == TRUE)
      UnfoldAll(data);
  }

  LEAVE();
}

///
/// FoldSignature()
/*----------------------------------------------------------------------*
 * A number that describes which visible rows show a fold symbol. If it *
 * changes (e.g. after typing a "{") the gutter has to be redrawn.      *
 *----------------------------------------------------------------------*/
ULONG FoldSignature(struct InstData *data)
{
  ULONG sig = 0;

  ENTER();

  if(data->folding == TRUE && data->totallines > 0)
  {
    struct pos_info pos;
    struct line_node *line;
    LONG row;

    GetLine(data, data->visual_y, &pos);
    line = pos.line;

    for(row = 0; row <= data->maxlines && line != NULL; row++)
    {
      if(isFlagSet(line->flags, LNF_FOLD_HEAD))
        sig += (ULONG)(row + 1) * 3;
      else if(IsFoldable(data, line) == TRUE)
        sig += (ULONG)(row + 1) * 5;

      line = FoldNextVisible(line);
    }
  }

  RETURN(sig);
  return sig;
}

///
/// FoldPointerOver()
/*----------------------------------------------------------------------*
 * Is the mouse (window coordinates) over a fold symbol, i.e. over the  *
 * fold column of a line that can be collapsed or expanded?             *
 *----------------------------------------------------------------------*/
BOOL FoldPointerOver(struct InstData *data, LONG mx, LONG my)
{
  BOOL result = FALSE;

  ENTER();

  if(data->folding == TRUE && data->gutter > 0 && data->shown == TRUE &&
     mx >= _mleft(data->object) + data->gutter - FOLD_COLUMN(data) - 1 &&
     mx < _mleft(data->object) + data->gutter &&
     my >= data->ypos && my < _mbottom(data->object))
  {
    LONG row = (my - data->ypos) / data->fontheight;

    if(data->visual_y + row <= data->totallines)
    {
      struct pos_info pos;

      GetLine(data, data->visual_y + row, &pos);
      if(pos.line != NULL && (isFlagSet(pos.line->flags, LNF_FOLD_HEAD) || IsFoldable(data, pos.line) == TRUE))
        result = TRUE;
    }
  }

  RETURN(result);
  return result;
}

///
/// FoldUpdateEvents()
/*----------------------------------------------------------------------*
 * The pointer over the fold symbols needs mouse move events. Called    *
 * when folding is switched on or off while the object is set up.       *
 *----------------------------------------------------------------------*/
void FoldUpdateEvents(struct InstData *data)
{
  ENTER();

  if(isFlagSet(data->flags, FLG_SetupDone))
  {
    DoMethod(_win(data->object), MUIM_Window_RemEventHandler, &data->ehnode);

    if(data->folding == TRUE)
      setFlag(data->ehnode.ehn_Events, IDCMP_MOUSEMOVE);
    else if(data->PointerObj == NULL)
      clearFlag(data->ehnode.ehn_Events, IDCMP_MOUSEMOVE);

    DoMethod(_win(data->object), MUIM_Window_AddEventHandler, &data->ehnode);

    if(data->folding == FALSE)
      SetFoldPointer(data, data->object, FALSE);
  }

  LEAVE();
}

///
