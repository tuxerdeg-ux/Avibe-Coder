# AvibeEditor.mcc – geaenderte Kopie von TextEditor.mcc

`AvibeEditor.mcc` ist eine **geaenderte Kopie** von TextEditor.mcc
(<https://github.com/amiga-mui/texteditor>, Stand Commit `ceef9b7`,
Version 15.56) und steht wie das Original unter der
GNU Lesser General Public License 2.1 oder spaeter (`COPYING`).
Copyright (C) 1997-2000 Allan Odgaard, Copyright (C) 2005-2021 TextEditor.mcc
Open Source Team, Aenderungen Copyright (C) 2026 Christian Foltin.

Das System-`TextEditor.mcc` wird nicht ersetzt; beide Klassen koennen
nebeneinander installiert sein. `AvibeEditor.mcc` liest keine Einstellungen
von `TextEditor.mcp` mehr (siehe Aenderung 8).

## Aenderungen gegenueber dem Original

1. **Klassenname** `AvibeEditor.mcc` (`MUIC_AvibeEditor` in
   `include/mui/AvibeEditor_mcc.h`), Version 1.0. Alle Bezeichner `MUIA_`/`MUIM_`/`MUIV_`/`MUIP_`/`MUIF_TextEditor_*` und
   `TextEditor_Dummy` heissen jetzt `..._AvibeEditor_*` bzw. `AvibeEditor_Dummy`
   (alles in `include/mui/AvibeEditor_mcc.h`, `TextEditor_mcc.h` entfaellt);
   ihre Werte (Tag-Basis `0xad000000`) bleiben unveraendert. Umbenannt wurden ausserdem der Name des
   Clipboard-Server-Prozesses und des Speicherpools.
2. **Zeilennummernrand**, neue Attribute:
   - `MUIA_AvibeEditor_LineNumbers` [ISG] BOOL: Rand ein/aus.
   - `MUIA_AvibeEditor_LineNumberDigits` [ISG] ULONG: Mindestbreite in
     Ziffern (Standard 4; der Rand wird bei Bedarf breiter, auch beim Tippen,
     wenn die Zeilenzahl eine Ziffer mehr braucht).
   Der Rand ist Teil des Objekts und wird mit dem Text gezeichnet. Nur mit
   `MUIV_AvibeEditor_WrapMode_NoWrap`.
3. **Textbereich-Geometrie:** `_mleft(obj)` und `_mwidth(obj)` wurden an
   62 Stellen durch `TLEFT(data)` und `TWIDTH(data)` ersetzt (Definition in
   `mcc/private.h`). Sie ziehen die Randbreite `data->gutter` ab. Der
   Doppelpuffer behaelt bewusst die volle Objektbreite.
4. **Neue Funktionen** in `mcc/MixedFunctions.c`: `GutterWidth()`,
   `DrawGutter()`, `ApplyGutter()`. `DrawGutter()` wird am Ende von
   `DumpText()` (nur bei geaenderter erster Zeile, Zeilenzahl oder
   Scrollversatz) und nach jedem vollstaendigen `MUIM_Draw` (immer)
   aufgerufen. Weitere Stellen: `ResetDisplay()`, `mShow()`, `mHide()`,
   `mSet()`, `mGet()`.
5. Entfernt: `mmakefile.src` (AROS), `TextEditor-Test.c` und `Makefile.dep`
   (wird beim ersten `make` neu erzeugt). Das Makefile baut nur noch die MCC.
6. **Whitespace-Anzeige** (`MUIA_AvibeEditor_ShowWhitespace`): `private.h`
   (`showWhitespace`), `GetSetAttrs.c` (Get/Set, Set loest `DumpText()` aus),
   `PrintLineWithStyles.c` (`DrawWhitespace()`, aufgerufen in `PrintLine()`
   nach dem Textzeichnen).
7. **Code-Folding** (`MUIA_AvibeEditor_Folding`, Stufe 1): neue Datei
   `mcc/Folding.c` (Faltbereiche, `FoldAt()`, `UnfoldAt()`, `UnfoldAll()`,
   `FoldEditGuard()`, `FoldFixCursor()`); `line_node.flags` mit
   `LNF_FOLD_HEAD`/`LNF_FOLD_HIDDEN`; `VisualHeight()` liefert 0 fuer
   versteckte Zeilen; `DumpText()` und `PrintLine()` ueberspringen sie;
   Faltsymbole und echte Zeilennummern in `DrawGutter()`, Klick in
   `HandleInput.c`, `...`-Marke `DrawFoldMarker()` in
   `PrintLineWithStyles.c`; `GoUp()`/`GoDown()` ueberspringen versteckte
   Zeilen; Aufklappen vor Aenderungen in den `Key_*()`-Funktionen, Undo/Redo
   und `InsertText`.
8. **Eigene Einstellungs-IDs, kein `TextEditor.mcp`:** Die Konfigurations-IDs
   heissen jetzt `MUICFG_AvibeEditor_*` (Werte `0xad000a50`..`0xad000a6f`,
   Standardwerte `CFG_AvibeEditor_*_Def` in `mcc/avibe_config.h`, frueher
   `mcp/TextEditor_mcp.h`). Dadurch wirken Einstellungen von `TextEditor.mcp`
   nicht mehr auf diese Klasse. Die Klasse fordert kein `TextEditor.mcp` mehr
   an (`used_mcps` entfernt) und es gibt keine Warnung ueber eine
   inkompatible Tastenbelegung mehr (`CONFIG_VERSION` entfernt). Ohne eigene
   Prefs-Klasse gelten die Standardwerte (Tabbreite 4, Standardfarben,
   System-Festbreitenschrift, Standard-Tastenbelegung).
9. **Einstellungen von der Anwendung:** Attribut `MUIA_AvibeEditor_Settings`
   [IS.] (`struct AvibeEditorSettings`, siehe `AvibeEditor_mcc.h`): Tabbreite,
   Cursorbreite, Blinken, Festbreitenschrift (`"name/groesse"`) sowie Text-,
   Hintergrund- und Auswahlfarbe (MUI-Stiftangaben). `ConfigItem()` in
   `mcc/InitConfig.c` liefert diese Werte vor den MUI-Konfigurationswerten
   (Standardwerte bleiben, wenn ein Wert nicht gesetzt ist). Sie gelten beim
   naechsten `MUIM_Setup`, also nach dem erneuten Oeffnen des Fensters.

Der Code ist in Avibe Coder 1.0 auf einem Pegasos 2 (AmigaOS 4.1) gebaut und getestet.
Uebersicht und Vergleich mit dem Original: `README.md` in diesem Ordner.

## Bauen (AmigaOS 4)

```
cd editor_mcc/mcc
make OS=os4            # Release (-Os); auf Debian: ppc-amigaos-gcc
make OS=os4 debug      # Debug-Build (-O0 -DDEBUG, mit Speicher-Tracking)
```

Ergebnis: `bin_os4/AvibeEditor.mcc`. Nach `MUI:Libs/MUI/` kopieren und mit
`Avail FLUSH` den Speicher freigeben, damit die Klasse neu geladen wird.
Der erste `make`-Lauf erzeugt `Makefile.dep`.

## 10. Syntax-Faerbung (`MUIA_AvibeEditor_SyntaxHook`, `MUIM_AvibeEditor_Colorize`)

Neue Datei `mcc/Syntax.c`. Die Anwendung setzt einen Hook (`MUIA_AvibeEditor_SyntaxHook`), der eine Zeile in gefaerbte Bereiche zerlegt (`struct AvibeSyntaxMsg`), und eine Farbtabelle (`MUIA_AvibeEditor_SyntaxColors`, 16 Eintraege nach Tokenart, `AVIBE_SYN_RGB(0xRRGGBB)` oder 0). `MUIM_AvibeEditor_Colorize` laeuft ueber alle Zeilen, ruft den Hook mit dem Zustand der Vorzeile auf und ersetzt `line->line.Colors` (die vorhandene Farbliste des Editors, 1-basierte Spalten) direkt. Es entsteht kein Undo-Eintrag, `HasChanged` bleibt unberuehrt, und die Export-Hooks lesen die Farben nicht; gespeichert wird also reiner Text. Aenderungen werden erkannt (Vergleich alt/neu), die sichtbaren Zeilen einmal neu gezeichnet. Ohne Hook entfernt der Aufruf alle Farben; ab 8 MB Text werden die restlichen Zeilen nicht mehr gefaerbt.

## Editor-Komfort (Version 1.0, Entwurf)

- `MUIA_AvibeEditor_AutoIndent` [ISG]: Return uebernimmt die Einrueckung der Vorzeile (`AutoIndentAfterReturn()` in `mcc/Comfort.c`, aufgerufen in `Key_Return()`).
- `MUIM_AvibeEditor_MatchBracket`: sucht die Partnerklammer zu ( ) [ ] { } am Cursor, rahmt beide ein (`AVIBE_MATCH_MARK`, `DrawBracketFrames()` in `PrintLineWithStyles.c`) und liefert die Position.
- Tastenwuensche an die Anwendung (`ReactOnRawKey()` in `HandleInput.c`, per `MUIM_Application_ReturnID`, `AVIBE_KEYREQ_#?`): F3, Umschalt-F3, Strg-G, Tab bei mehrzeiliger Auswahl, Umschalt-Tab. Nicht im Nur-Lesen-Modus.

## MUIM_AvibeEditor_UndoGroup (Undo-Gruppen)

Neue Methode `MUIM_AvibeEditor_UndoGroup` (ULONG begin). Alle Undo-Schritte, die zwischen einem Aufruf mit TRUE und einem mit FALSE gespeichert werden, werden mit einem einzigen Undo bzw. Redo zurueckgenommen (`UserAction.chain`, `UndoChain()`/`RedoChain()` in Comfort.c). Von `EditLines` (Auskommentieren, Ein-/Ausruecken) benutzt, damit Loeschen und Einfuegen ein Undo-Schritt sind.
