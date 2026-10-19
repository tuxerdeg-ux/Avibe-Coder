#ifndef AVIBE_REGEX_H
#define AVIBE_REGEX_H

/*
 * Kleine Engine fuer regulaere Ausdruecke (Backtracking, ohne Abhaengigkeit
 * vom SDK). Arbeitet auf Bytes (ISO Latin1) und zeilenorientiert.
 *
 * Unterstuetzt: Literale, . [abc] [a-z] [^abc], \d \D \w \W \s \S, \b \B,
 * ^ und $ (Zeilenanfang/-ende), Gruppen (...) und (?:...), Alternative |,
 * Wiederholungen * + ? {n} {n,} {n,m}, jeweils auch traege (*? +? ?? {n,m}?),
 * Escapes \n \t \r \f \xHH und \<Zeichen>.
 * "." und negierte Klassen treffen keinen Zeilenumbruch.
 * Nicht unterstuetzt: Rueckverweise im Muster, Lookahead.
 */

#include <exec/types.h>

#define AVIBE_REGEX_MAXGROUPS 9
#define AVIBE_REGEX_CAPS      (2 * (AVIBE_REGEX_MAXGROUPS + 1))

struct AvibeRegex;

/* Muster uebersetzen. NULL bei Fehler; dann steht der Grund in error. */
struct AvibeRegex *AvibeRegexCompile(const char *pattern, BOOL ignoreCase,
                                     char *error, ULONG errorSize);

void AvibeRegexFree(struct AvibeRegex *re);

/*
 * Erstes Vorkommen ab start suchen. caps[2*n], caps[2*n+1] sind Anfang und
 * Ende der Gruppe n (Gruppe 0 = ganzer Treffer, -1 = nicht beteiligt).
 * Rueckgabe: 1 Treffer, 0 kein Treffer, -1 Abbruch (Muster zu aufwendig).
 */
int AvibeRegexSearch(struct AvibeRegex *re, const UBYTE *text, ULONG length,
                     ULONG start, LONG caps[AVIBE_REGEX_CAPS]);

#endif /* AVIBE_REGEX_H */
