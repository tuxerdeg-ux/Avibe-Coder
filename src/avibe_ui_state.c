#define __USE_INLINE__

#include <exec/types.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>
#include <mui/AvibeEditor_mcc.h>

#include <proto/intuition.h>
#include <proto/muimaster.h>

#include "../editor_mcc/include/mui/AvibeEditor_mcc.h"
#include "avibe_lamp.h"
#include "avibe_ui_state.h"
#include "avibe_locale.h"
#include "avibe_msg.h"

static ULONG AvibeUiAppendNumber(char *buffer, ULONG offset, ULONG value)
{
    char digits[10];
    ULONG count = 0;

    do
    {
        digits[count++] = (char)('0' + value % 10);
        value /= 10;
    } while (value != 0 && count < sizeof(digits));

    while (count != 0)
        buffer[offset++] = digits[--count];

    return offset;
}

void AvibeUiShowMessage(Object *app, Object *window, CONST_STRPTR title,
                        CONST_STRPTR message)
{
    MUI_Request(app, window, 0, title, MSG(MSG_OK), "%s", message);
}

void AvibeUiShowFileError(Object *app, Object *window, CONST_STRPTR action,
                          CONST_STRPTR path, LONG dosError)
{
    MUI_Request(app, window, 0, MSG(MSG_FILE_ERROR), MSG(MSG_OK),
                MSG(MSG_S_S_DOS_ERROR_LD), action, path, dosError);
}

void AvibeUiUpdateWindowTitle(Object *window, CONST_STRPTR documentPath,
                              BOOL changed)
{
    static char title[256];
    const char *suffix = MSG(MSG_AVIBE_CODER);
    CONST_STRPTR fileName = documentPath;
    ULONG index;
    ULONG start = 0;
    ULONG length = 0;

    if (window == NULL)
        return;
    if (fileName == NULL)
        fileName = MSG(MSG_UNTITLED);

    for (index = 0; fileName[index] != '\0'; index++)
    {
        if (fileName[index] == ':' || fileName[index] == '/')
            start = index + 1;
    }

    fileName += start;
    while (fileName[length] != '\0' && length < sizeof(title) - 32)
    {
        title[length] = fileName[length];
        ++length;
    }

    if (changed)
        title[length++] = ' ';
    title[length++] = changed ? '*' : '-';
    title[length++] = ' ';

    for (index = 0; suffix[index] != '\0'; index++)
        title[length++] = suffix[index];

    title[length] = '\0';
    set(window, MUIA_Window_Title, title);
}

static BOOL AvibeUiLampActive = FALSE;
static Object *AvibeUiLamp = NULL;
static LONG AvibeUiLampBusy = -1;   /* -1 = noch nicht gesetzt */

Object *AvibeUiCreateStatusLamp(void)
{
    /* Fehlt Lamp.mcc, liefert MUI_NewObject() NULL (ohne Fehlerfenster). */
    Object *lamp = MUI_NewObject(MUIC_Lamp,
                                 MUIA_Lamp_Type, MUIV_Lamp_Type_Small,
                                 MUIA_Lamp_ColorType, MUIV_Lamp_ColorType_Color,
                                 MUIA_Lamp_Color, MUIV_Lamp_Color_Ok,
                                 MUIA_FixWidth, 14,
                                 MUIA_FixHeight, 14,
                                 TAG_DONE);

    AvibeUiLampActive = lamp != NULL;
    AvibeUiLamp = lamp;
    AvibeUiLampBusy = 0;
    if (lamp == NULL)
        lamp = HSpace(0);
    return lamp;
}

void AvibeUiSetStatusBusy(BOOL busy)
{
    LONG wanted = busy ? 1 : 0;

    if (AvibeUiLamp == NULL || AvibeUiLampBusy == wanted)
        return;
    AvibeUiLampBusy = wanted;
    set(AvibeUiLamp, MUIA_Lamp_Color,
        busy ? MUIV_Lamp_Color_Error : MUIV_Lamp_Color_Ok);
}

CONST_STRPTR AvibeUiInitialStatusText(void)
{
    return AvibeUiLampActive ? MSG(MSG_LINE_1_COLUMN_1)
                             : MSG(MSG_READY_LINE_1_COLUMN_1);
}

void AvibeUiUpdateStatusLine(Object *status, Object *editor, BOOL changed,
                             CONST_STRPTR lineEnding)
{
    static char line[128];
    const char *prefix = AvibeUiLampActive ? MSG(MSG_LINE) : MSG(MSG_READY_LINE);
    const char *middle = MSG(MSG_COLUMN);
    const char *modified = MSG(MSG_MODIFIED);
    const char *saved = MSG(MSG_UNMODIFIED);
    static const char eolPrefix[] = "  |  ";
    const char *foldedSuffix = MSG(MSG_FOLDED);
    ULONG cursorX = 0;
    ULONG cursorY = 0;
    ULONG folded = 0;
    ULONG length = 0;
    ULONG index;
    CONST_STRPTR stateText = changed ? modified : saved;

    if (status == NULL || editor == NULL)
        return;

    get(editor, MUIA_AvibeEditor_CursorX, &cursorX);
    get(editor, MUIA_AvibeEditor_CursorY, &cursorY);

    for (index = 0; prefix[index] != '\0'; index++)
        line[length++] = prefix[index];
    length = AvibeUiAppendNumber(line, length, cursorY + 1);
    for (index = 0; middle[index] != '\0'; index++)
        line[length++] = middle[index];
    length = AvibeUiAppendNumber(line, length, cursorX + 1);
    for (index = 0; stateText[index] != '\0'; index++)
        line[length++] = stateText[index];

    if (lineEnding != NULL)
    {
        for (index = 0; eolPrefix[index] != '\0'; index++)
            line[length++] = eolPrefix[index];
        for (index = 0; lineEnding[index] != '\0' && length < sizeof(line) - 1;
             index++)
            line[length++] = lineEnding[index];
    }

    /* Eingeklappte Bloecke (Code-Folding) anzeigen. */
    get(editor, MUIA_AvibeEditor_FoldedBlocks, &folded);
    if (folded != 0)
    {
        for (index = 0; eolPrefix[index] != '\0'; index++)
            line[length++] = eolPrefix[index];
        length = AvibeUiAppendNumber(line, length, folded);
        for (index = 0; foldedSuffix[index] != '\0'; index++)
            line[length++] = foldedSuffix[index];
    }

    line[length] = '\0';
    set(status, MUIA_Text_Contents, line);
}