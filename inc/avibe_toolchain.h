#ifndef AVIBE_TOOLCHAIN_H
#define AVIBE_TOOLCHAIN_H

/*
 * Compiler-Konfiguration und SDK-Erkennung (reine Funktionen, auf dem
 * Linux-Rechner getestet: tests/toolchain_test.c).
 *
 * Globale Werte stehen in den Einstellungen (Seite Development). Ein Projekt
 * kann Compiler und Standardoptionen in Avibe.project ueberschreiben
 * (compiler=, stdflags=). Daraus entsteht die effektive Konfiguration, die der
 * Makefile-Generator benutzt.
 */

#include <exec/types.h>
#include "avibe_projectfile.h"

#define AVIBE_TC_COMPILERLEN 64
#define AVIBE_TC_FLAGSLEN    96
#define AVIBE_TC_DIRLEN      320   /* wie AVIBE_PREFS_DIRLEN */

#define AVIBE_TC_DEFAULT_COMPILER "gcc"
#define AVIBE_TC_DEFAULT_FLAGS    "-Wall -Wextra -O2"

struct AvibeToolchain
{
    char compiler[AVIBE_TC_COMPILERLEN];   /* z. B. gcc, ppc-amigaos-gcc */
    char stdFlags[AVIBE_TC_FLAGSLEN];      /* Standardoptionen fuer jede Datei */
    char incDir[AVIBE_TC_DIRLEN];          /* zusaetzlicher Include-Ordner (-I), leer = keiner */
    char libDir[AVIBE_TC_DIRLEN];          /* zusaetzlicher Bibliotheksordner (-L), leer = keiner */
};

/* Standardwerte: gcc, "-Wall -Wextra -O2", keine Pfade. */
void AvibeToolchainDefaults(struct AvibeToolchain *tc);

/*
 * Effektive Konfiguration: global (NULL = Standardwerte; leere Felder werden
 * durch Standardwerte ersetzt) und darueber compiler=/stdflags= des Projekts.
 */
void AvibeToolchainResolve(const struct AvibeToolchain *global,
                           const struct AvibeProjectInfo *info,
                           struct AvibeToolchain *out);

/* Gibt es diesen Ordner oder diese Datei? (Amiga: Lock, Test: Dateisystem.) */
typedef BOOL (*AvibeExistsFunc)(const char *path, void *context);

struct AvibeSdkInfo
{
    BOOL found;                      /* Wurzelordner (z. B. SDK:) vorhanden */
    char root[AVIBE_TC_DIRLEN];
    char compiler[AVIBE_TC_DIRLEN];  /* gefundener Compiler oder leer */
    char incDir[AVIBE_TC_DIRLEN];    /* erster gefundener Include-Ordner oder leer */
    char libDir[AVIBE_TC_DIRLEN];    /* erster gefundener Bibliotheksordner oder leer */
};

/* Suchort fuer die Erkennung: root wie "SDK:" (mit ':' oder '/' am Ende). */
void AvibeToolchainDetect(const char *root, AvibeExistsFunc exists,
                          void *context, struct AvibeSdkInfo *out);

/* Kurzer Text fuer die Anzeige (mehrere Zeilen). */
void AvibeToolchainReport(const struct AvibeSdkInfo *sdk, char *out,
                          ULONG size);

#endif /* AVIBE_TOOLCHAIN_H */
