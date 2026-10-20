/***************************************************************************

 AvibeEditor.mcc - based on TextEditor.mcc (LGPL 2.1)

 Syntax colouring (MUIA_AvibeEditor_SyntaxHook): the application splits each
 line into coloured ranges, this file turns them into the per-line colour
 arrays (struct LineColor) the editor already knows how to draw. The colour
 arrays are replaced directly: no undo entry, no "text changed" flag, and
 the export hooks never look at them.

***************************************************************************/

#include <string.h>

#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/utility.h>

#include "private.h"
#include "Debug.h"

// stop colouring beyond this amount of text (keeps the GUI responsive)
#define SYN_MAX_BYTES  (8L * 1024L * 1024L)

/// SameColors()
// are both colour arrays identical?
static BOOL SameColors(const struct LineColor *a, const struct LineColor *b)
{
  if(a == NULL || a->column == EOC)
    return (b == NULL || b->column == EOC);

  if(b == NULL)
    return FALSE;

  while(a->column != EOC && b->column != EOC)
  {
    if(a->column != b->column || a->color.color != b->color.color || a->color.isRGB != b->color.isRGB)
      return FALSE;
    a++;
    b++;
  }

  return (a->column == EOC && b->column == EOC);
}

///
/// ApplyTokens()
/*--------------------------------------------------------------------*
 * Replace the colours of one line. Returns TRUE if they changed.     *
 * Columns are 1-based (see AddColorToLine()).                        *
 *--------------------------------------------------------------------*/
static BOOL ApplyTokens(struct InstData *data, struct line_node *line, const struct AvibeSyntaxMsg *msg, const struct TEColor *def)
{
  struct Grow grow;
  struct LineColor entry;
  struct LineColor *colors = NULL;
  BOOL changed = FALSE;
  BOOL failed = FALSE;
  ULONG i;
  ULONG count = msg->count;

  ENTER();

  if(count > msg->maxTokens)
    count = msg->maxTokens;

  InitGrow(&grow, data->mypool, sizeof(struct LineColor));

  for(i = 0; i < count; i++)
  {
    const struct AvibeSyntaxToken *t = &msg->tokens[i];
    ULONG rgb;
    ULONG end;

    if(t->type >= AVIBE_SYN_TYPES || t->length == 0 || t->start >= msg->length)
      continue;

    rgb = data->synColors[t->type];
    if(rgb == 0)
      continue;

    end = t->start + t->length;
    if(end > msg->length)
      end = msg->length;

    entry.column = t->start + 1;
    entry.color.color = 0xff000000UL | (rgb & 0x00ffffffUL);
    entry.color.isRGB = TRUE;
    AddToGrow(&grow, &entry);

    // back to the text colour, unless a coloured token follows right away
    if(end < msg->length && (i + 1 >= count || msg->tokens[i + 1].start != end ||
       msg->tokens[i + 1].type >= AVIBE_SYN_TYPES || data->synColors[msg->tokens[i + 1].type] == 0))
    {
      entry.column = end + 1;
      entry.color = *def;
      AddToGrow(&grow, &entry);
    }
  }

  if(grow.itemCount > 0)
  {
    entry.column = EOC;
    entry.color.color = 0;
    entry.color.isRGB = FALSE;
    AddToGrow(&grow, &entry);

    colors = (struct LineColor *)grow.array;
    if(colors == NULL)
      failed = TRUE;
  }

  if(failed == FALSE && SameColors(line->line.Colors, colors) == FALSE)
  {
    if(line->line.Colors != NULL)
      FreeVecPooled(data->mypool, line->line.Colors);

    line->line.Colors = colors;
    changed = TRUE;
  }
  else if(colors != NULL)
  {
    FreeVecPooled(data->mypool, colors);
  }

  RETURN(changed);
  return changed;
}

///
/// Colorize()
/*--------------------------------------------------------------------*
 * Walk over all lines, ask the hook for the coloured ranges and      *
 * store them. Without hook all colours are removed. The visible      *
 * lines are redrawn once at the end if something has changed.        *
 *--------------------------------------------------------------------*/
IPTR Colorize(struct InstData *data)
{
  BOOL changed = FALSE;
  struct line_node *line;
  struct TEColor def;
  struct AvibeSyntaxToken tokens[AVIBE_SYN_MAXTOKENS];
  struct AvibeSyntaxMsg msg;
  ULONG state = 0;
  LONG bytes = 0;

  ENTER();

  SetDefaultColor(data, &def);

  line = GetFirstLine(&data->linelist);
  while(line != NULL)
  {
    if(data->synHook == NULL || bytes > SYN_MAX_BYTES)
    {
      // no colouring (or too much text): remove old colours
      if(line->line.Colors != NULL)
      {
        FreeVecPooled(data->mypool, line->line.Colors);
        line->line.Colors = NULL;
        changed = TRUE;
      }
    }
    else
    {
      LONG length = line->line.Length;

      if(length > 0 && line->line.Contents[length-1] == '\n')
        length--;

      bytes += line->line.Length;

      msg.text = line->line.Contents;
      msg.length = length;
      msg.state = state;
      msg.tokens = tokens;
      msg.maxTokens = AVIBE_SYN_MAXTOKENS;
      msg.count = 0;

      state = (ULONG)CallHookA(data->synHook, data->object, &msg);

      if(ApplyTokens(data, line, &msg, &def) == TRUE)
        changed = TRUE;
    }

    line = GetNextLine(line);
  }

  if(changed == TRUE && data->shown == TRUE && data->update == TRUE && isFlagClear(data->flags, FLG_Quiet))
  {
    DumpText(data, data->visual_y, 0, data->maxlines, TRUE);
    SetCursor(data, data->CPos_X, data->actualline, TRUE);
  }

  RETURN(changed);
  return changed;
}

///
