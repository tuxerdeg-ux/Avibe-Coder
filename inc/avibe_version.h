/* Versionsangaben des Programms Avibe Coder (einzige Stelle fuer die Version). */
#ifndef AVIBE_VERSION_H
#define AVIBE_VERSION_H

#define AVIBE_VERSION_MAJOR 0
#define AVIBE_VERSION_MINOR 3
#define AVIBE_VERSION_DATE  "19.10.2026"

#define AVIBE_STR_(x) #x
#define AVIBE_STR(x)  AVIBE_STR_(x)

/* Versionsnummer als Text, z.B. "0.1". */
#define AVIBE_VERSION_STRING \
    AVIBE_STR(AVIBE_VERSION_MAJOR) "." AVIBE_STR(AVIBE_VERSION_MINOR)

/* Angaben fuer MUIA_Application_# (Grundlage der Aboutbox). Die Zeichenkette
 * \251 ist das Copyright-Zeichen in ISO Latin1 (0xA9). */
#define AVIBE_AUTHOR      "Christian Foltin"
#define AVIBE_COPYRIGHT   "\251 2026 Christian Foltin"
#define AVIBE_DESCRIPTION "Entwicklungsumgebung fuer AmigaOS 4"

/* AmigaOS-Versionskennung fuer die Befehle Version und Workbench. */
#define AVIBE_VER_STRING \
    "$VER: Avibe_Coder " AVIBE_VERSION_STRING " (" AVIBE_VERSION_DATE ")"

#endif /* AVIBE_VERSION_H */
