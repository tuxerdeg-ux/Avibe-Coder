#ifndef AVIBE_LAMP_H
#define AVIBE_LAMP_H

/*
 * Lamp.mcc (gehoert zu MUI 5, optional): Statuslampe vor der Statuszeile.
 * Die Konstanten stehen auch in <mui/Lamp_mcc.h>; hier sind sie nur
 * hinterlegt, damit der Bau nicht von diesem Header abhaengt.
 */

#include <libraries/mui.h>

#ifndef MUIC_Lamp
#define MUIC_Lamp                       "Lamp.mcc"
#define MUIA_Lamp_Type                  0x85b90001
#define MUIA_Lamp_Color                 0x85b90002
#define MUIA_Lamp_ColorType             0x85b90003
#define MUIV_Lamp_Type_Tiny             0
#define MUIV_Lamp_Type_Small            1
#define MUIV_Lamp_Type_Medium           2
#define MUIV_Lamp_ColorType_Color       1
#define MUIV_Lamp_Color_Off             0
#define MUIV_Lamp_Color_Ok              1
#define MUIV_Lamp_Color_Warning         2
#define MUIV_Lamp_Color_Error           3
#define MUIV_Lamp_Color_Processing      5
#endif

#endif /* AVIBE_LAMP_H */
