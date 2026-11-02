/* Aufruf: gcc -Wall -Wextra -Itests/stub/editcmd -Iinc -Ilibrary/include -include tests/stub/editcmd/avibe_editor.h -o /tmp/editcmd_test tests/editcmd_test.c src/avibe_editcmd.c && /tmp/editcmd_test */
/* Host-Test fuer avibe_editcmd.c mit einem Editor-Attrappen-Objekt. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <exec/types.h>
#include <mui/AvibeEditor_mcc.h>
#include "avibe_editcmd.h"
#include "avibe_highlight.h"

static char buf[4096];
static long selA = -1, selB = -1, cur = 0;   /* Offsets */

static long Off(long x, long y)
{
    long o = 0;
    while (y-- > 0) o += (long)(strchr(buf + o, '\n') - (buf + o)) + 1;
    return o + x;
}
static void XY(long o, ULONG *x, ULONG *y)
{
    long i; *x = 0; *y = 0;
    for (i = 0; i < o; i++) { if (buf[i] == '\n') { (*y)++; *x = 0; } else (*x)++; }
}
unsigned long DoMethod(Object *o, unsigned long m, ...)
{
    va_list ap; va_start(ap, m);
    (void)o;
    if (m == MUIM_AvibeEditor_BlockInfo)
    {
        LONG *sx = va_arg(ap, LONG *), *sy = va_arg(ap, LONG *), *ex = va_arg(ap, LONG *), *ey = va_arg(ap, LONG *);
        ULONG x, y;
        if (selA < 0) return 0;
        XY(selA, &x, &y); *sx = x; *sy = y; XY(selB, &x, &y); *ex = x; *ey = y; return 1;
    }
    if (m == MUIM_AvibeEditor_MarkText)
    {
        long sx = va_arg(ap, long), sy = va_arg(ap, long), ex = va_arg(ap, long), ey = va_arg(ap, long);
        selA = Off(sx, sy); selB = Off(ex, ey); cur = selB; return 1;
    }
    if (m == MUIM_AvibeEditor_ARexxCmd)
    {
        char *c = va_arg(ap, char *);
        if (!strcmp(c, "DELETE") && selA >= 0)
        { memmove(buf + selA, buf + selB, strlen(buf + selB) + 1); cur = selA; selA = selB = -1; }
        return 1;
    }
    if (m == MUIM_AvibeEditor_InsertText)
    {
        char *t = va_arg(ap, char *); size_t n = strlen(t);
        memmove(buf + cur + n, buf + cur, strlen(buf + cur) + 1); memcpy(buf + cur, t, n); cur += n; return 1;
    }
    return 0;
}
void get(Object *o, unsigned long a, void *p)
{
    ULONG x, y; (void)o; XY(cur, &x, &y);
    if (a == MUIA_AvibeEditor_CursorX) *(ULONG *)p = x;
    if (a == MUIA_AvibeEditor_CursorY) *(ULONG *)p = y;
}
void set(Object *o, unsigned long a, unsigned long v)
{
    ULONG x, y; (void)o; XY(cur, &x, &y);
    if (a == MUIA_AvibeEditor_CursorY) cur = Off(x, (long)v);
    if (a == MUIA_AvibeEditor_CursorX) { XY(cur, &x, &y); cur = Off((long)v, (long)y); }
}
void FreeVec(void *p) { free(p); }
STRPTR AvibeEditorExportText(Object *o) { (void)o; return strdup(buf); }

static int fails;
static void Check(const char *name, const char *want)
{
    if (strcmp(buf, want)) { printf("FAIL %s: [%s] want [%s]\n", name, buf, want); fails++; }
    else printf("ok %s\n", name);
}
static void Reset(const char *t, long a, long b, long c) { strcpy(buf, t); selA = a; selB = b; cur = c; }

int main(void)
{
    Object *e = (Object *)1;
    Reset("a\nb\nc\n", 0, 4, 4);         /* Auswahl a..b (bis Ende von b+1?) */
    AvibeEditIndent(e, FALSE);
    Check("indent 2 lines", "\ta\n\tb\nc\n");
    AvibeEditIndent(e, TRUE);
    Check("unindent back", "a\nb\nc\n");
    Reset("x\n", -1, -1, 1);
    AvibeEditToggleComment(e, AVIBE_LANG_C);
    Check("comment line", "//x\n");
    AvibeEditToggleComment(e, AVIBE_LANG_C);
    Check("uncomment line", "x\n");
    Reset("    a\n\n  b\n", 0, 12, 12);
    AvibeEditToggleComment(e, AVIBE_LANG_PYTHON);
    Check("comment block keeps blank", "    #a\n\n  #b\n");
    AvibeEditToggleComment(e, AVIBE_LANG_PYTHON);
    Check("uncomment block", "    a\n\n  b\n");
    Reset("    a\n", -1, -1, 0);
    AvibeEditIndent(e, TRUE);
    Check("unindent 4 spaces", "a\n");
    Reset("\n\n", -1, -1, 0);
    AvibeEditIndent(e, FALSE);
    Check("indent empty line unchanged", "\n\n");
    printf("%d Fehler\n", fails);
    return fails != 0;
}
