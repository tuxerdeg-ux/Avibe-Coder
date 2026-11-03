/*
 * avibe_locale.h - Mehrsprachigkeit ueber AmigaOS-Kataloge (locale.library)
 *
 * Die englischen Texte sind eingebaut (src/avibe_msg.c, erzeugt aus
 * catalogs/avibe.cd). Gibt es fuer die Sprache des Benutzers einen Katalog
 * (PROGDIR:Catalogs/<Sprache>/avibe.catalog oder
 * LOCALE:Catalogs/<Sprache>/avibe.catalog), wird er benutzt.
 *
 * Avibe Coder - Copyright (C) 2026 Christian Foltin, alle Rechte vorbehalten
 */
#ifndef AVIBE_LOCALE_H
#define AVIBE_LOCALE_H

#include <exec/types.h>

struct AvibeMsgEntry
{
    ULONG id;
    const char *text;
};

extern const struct AvibeMsgEntry AvibeMsgTable[];

BOOL AvibeLocaleInit(void);
void AvibeLocaleFree(void);

/* TRUE, wenn die Oberflaeche deutsch ist (Einstellungen oder AvibeLanguage). */
BOOL AvibeLocaleIsGerman(void);

/* Liefert den Text zur ID (Katalog, sonst eingebautes Englisch, nie NULL). */
CONST_STRPTR AvibeMsg(ULONG id);

#define MSG(id) AvibeMsg(id)

#endif /* AVIBE_LOCALE_H */
