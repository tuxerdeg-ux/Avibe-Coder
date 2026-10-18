# Konzept: Code-Folding in AvibeEditor.mcc

Stand: 16.10.2026 – Entwurf, noch kein Code. Entscheidungen von Christian:
faltbar sind Klammerbloecke `{ }`, Einrueckungsebenen und Marker-Kommentare;
Bedienung per Klick am linken Rand; ein eingeklappter Block zeigt die
Kopfzeile mit einer `...`-Marke.

## Grundidee

TextEditor.mcc rechnet vertikal in **Anzeigezeilen**, nicht in Textzeilen:
`line_node.visual` ist die Anzahl Anzeigezeilen einer Textzeile (bei NoWrap
immer 1), `totallines` ist deren Summe, `GetLine(visual_y)` und `CountLines()`
bilden Anzeigezeile <-> Textzeile ab, und `VisualHeight()` ist die einzige
Stelle, die `visual` berechnet.

Eine versteckte Zeile bekommt `visual = 0`. Dadurch laufen Zeichnen,
Scrollleiste (`totallines`), Scrollen und Mausklick-Abbildung ohne weitere
Aenderung an den versteckten Zeilen vorbei. Der Text bleibt vollstaendig in
der Zeilenliste, Speichern und Export sind unveraendert.

## Datenmodell

- Neue Zeilen-Flags in `line_node.flags` (UWORD, noch frei): `LNF_FOLD_HEAD`
  (Kopfzeile eines eingeklappten Blocks) und `LNF_FOLD_HIDDEN` (versteckt).
- `VisualHeight()` liefert 0 fuer `LNF_FOLD_HIDDEN`.
- Der Faltbereich wird **nicht gespeichert**, sondern beim Einklappen aus dem
  Text berechnet und danach nur ueber die Flags markiert (Kopfzeile + n
  versteckte Zeilen direkt dahinter).
- Falten ist reiner Anzeigezustand: nicht Teil der Datei, nicht im Undo,
  wird beim Oeffnen/Neu verworfen.

## Faltbereiche (Prioritaet von oben nach unten)

1. **Marker**: `region` ... `endregion` in Kommentaren (genaue Schreibweise
   noch festlegen, z. B. `/* region */`, `// region`, `# region`).
2. **Klammern**: Kopfzeile, in der mehr `{` als `}` geoeffnet werden; der
   Bereich endet an der Zeile, in der die Tiefe wieder erreicht ist. Die
   schliessende Zeile wird mit versteckt. Klammern in Strings/Kommentaren
   werden in Stufe 1 noch mitgezaehlt (bekannte Einschraenkung).
3. **Einrueckung**: alle folgenden Zeilen mit tieferer Einrueckung als die
   Kopfzeile (Leerzeilen innerhalb eingeschlossen, Leerzeilen am Ende nicht).

Ob eine sichtbare Zeile faltbar ist, wird nur fuer die gerade gezeichneten
Zeilen geprueft (kurzer Blick auf Zeilenende und naechste Zeile). Der
Bereich selbst wird erst beim Klick berechnet. Dadurch bleibt eine
6-MB-Datei mit 100.000 Zeilen schnell.

## Darstellung

- Rand (Gutter): neben der Zeilennummer ein kleines Symbol – Dreieck nach
  rechts (eingeklappt), nach unten (faltbar/aufgeklappt), nichts sonst. Das
  Gutter wird dafuer um wenige Pixel breiter.
- Zeilennummern zeigen die **echten** Nummern; bei eingeklapptem Block
  springt die Nummerierung ueber die versteckten Zeilen.
- Hinter der Kopfzeile wird eine kleine Box mit `...` gezeichnet
  (`DrawFoldMarker()` neben `DrawWhitespace()` in `PrintLineWithStyles.c`).

## Bedienung

- Klick auf das Symbol im Rand klappt ein oder aus
  (`MUIM_AvibeEditor_ToggleFold`).
- Weitere Methoden fuer Menue und Tastatur, in Stufe 3:
  `MUIM_AvibeEditor_FoldAll`, `..._UnfoldAll`.
- Attribut `MUIA_AvibeEditor_Folding` schaltet die Funktion ein/aus (Menue
  `Ansicht > Code-Folding`).

## Verhalten bei Bearbeiten und Navigation

- Cursor darf nie in einer versteckten Zeile stehen: Auf/Ab, Bild auf/ab,
  Anfang/Ende ueberspringen versteckte Zeilen (`Navigation.c`).
- Tippen, Enter oder Loeschen in einer Kopfzeile klappt den Block vorher
  automatisch auf. Dasselbe gilt fuer Einfuegen, Import und Undo/Redo, die
  Zeilen verschieben: sicherheitshalber werden dabei **alle** Faltungen
  aufgehoben (spaeter verfeinern).
- Suchen: Ein Treffer in einer versteckten Zeile klappt den Block auf.
- Markieren und Kopieren ueber einen eingeklappten Block schliesst die
  versteckten Zeilen mit ein.
- Die inkrementellen Zaehler in `EditorStuff.c` (`totallines += 1`) gelten nur
  fuer sichtbare Zeilen; deshalb muss in versteckten Zeilen nie editiert werden.

## Umsetzung in Stufen (jeweils eigener Branch und Test auf der Pegasos2)

1. **Kern**: Flags, `VisualHeight()`, Faltbereich fuer Klammern, `FoldAt()` /
   `UnfoldAt()`, Zeichnen der `...`-Marke, Alles aufklappen bei Aenderungen,
   Klick im Rand. Test: Klammerblock ein-/ausklappen, Scrollleiste, Mausklick.
2. **Navigation und Zahlen**: Cursor ueberspringt versteckte Zeilen, echte
   Zeilennummern im Rand, Suche klappt auf, Statuszeile.
3. **Weitere Regeln und Bedienung**: Einrueckung, Marker, Menue
   (`Alles einklappen/ausklappen`, `Code-Folding` ein/aus).

## Risiken

- `->visual` kommt an 41 Stellen vor (EditorStuff.c 21, Navigation.c 10,
  MixedFunctions.c 6, GetSetAttrs.c 2, BlockOperators.c 1, SetBlock.c 1). Die
  meisten summieren nur Anzeigezeilen und laufen mit `visual = 0` unveraendert
  richtig. Heikel sind `Navigation.c` (Cursor springt zeilenweise und darf
  nicht in versteckten Zeilen landen) und die Zaehler in `EditorStuff.c`
  (`+= 1` / `-= 1`). Ein Fehler zeigt sich als verrutschte Zeilen oder
  Scrollleiste; daher kleine Stufen und Test nach jeder.
- Wir koennen hier nicht bauen; jede Stufe wird auf dem Zielrechner getestet.
- Im Modus mit Zeilenumbruch (`WrapMode` ungleich NoWrap) ist Folding nicht
  vorgesehen (Avibe Coder nutzt NoWrap).

## Entschieden (16.10.2026)

- Marker: `region` / `endregion` in `/* */`, `//` oder `#`-Kommentaren.
- Die schliessende `}`-Zeile wird mit versteckt; die Kopfzeile zeigt `...`.
