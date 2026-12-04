# Projekttagebuch – Avibe Coder

In dieser Datei werden Neuerungen und relevante Änderungen am Projekt
chronologisch mit Datum festgehalten.

## 12.10.2026

### Hauptfenster auf 1100 × 700 Pixel setzen

- Die Startgröße des Hauptfensters ist zentral in `inc/avibe_windows.h`
  auf 1100 × 700 Pixel festgelegt und wird beim Erzeugen in
  `src/avibe_windows.c` übergeben.
- Beim Test auf dem Pegasos2 öffnete sich das Fenster zunächst mit einer
  tatsächlichen MUI-Innenhöhe von 256 Pixeln. Der Bildschirm (1280 × 720)
  war groß genug.
- Ursache war das Layout: Textobjekte in den Seitenleisten und Registerseiten
  hatten nur ihre feste Texthöhe und konnten den verfügbaren vertikalen Platz
  nicht ausfüllen.
- Gewichtete `RectangleObject`-Füllobjekte wurden in den Seitenleisten und
  Registerseiten ergänzt. Das mehrzeilige Editor-Objekt erhielt ebenfalls ein
  Gewicht, damit es sich im Layout ausdehnen kann.
- Die Fenster-ID wurde entfernt, damit MUI keine gespeicherte Fenstergeometrie
  anstelle der konfigurierten Startgröße verwendet.
- DEV-Logging in `src/main.c` protokolliert Bildschirm-, äußere Fenster- und
  MUI-Innenmaße zur Laufzeitdiagnose.
- Ergebnis: Das Fenster öffnete sich anschließend auf dem Pegasos2 mit
  1100 × 700 Pixeln.
- Betroffene Dateien: `src/avibe_windows.c`, `src/avibe_editor.c`,
  `src/main.c`, `inc/avibe_windows.h` und `README.md`.

### Datei oeffnen und speichern implementiert

- Die Menueeintraege `Neu`, `Oeffnen...`, `Speichern` und `Beenden` wurden mit
  der MUI-Anwendungsschleife verbunden.
- `Oeffnen...` und das erste `Speichern` verwenden vorerst den MUI/ASL-
  Dateiauswahldialog; nach dem ersten Speichern merkt sich die Anwendung den
  Dokumentpfad.
- Die vorherige `Filepanel.mui`-Integration lieferte bei sichtbarem Dateinamen
  leere `File`- und `Drawer`-Attribute und blockierte beim Abbrechen. Der
  verschachtelte Filepanel-Ereignisloop und die dazugehoerigen Subwindows wurden
  entfernt. Der ASL-Dialog nutzt den Hauptfensterkontext ohne eigenen
  MUI-Ereignisloop.
- DEV-Logs protokollieren das Oeffnen, Bestaetigen oder Abbrechen des Dialogs,
  den Auswahlpfad sowie Datei-Lese-/Schreibstatus und Dateigroesse.
- Absturz nach der Auswahl behoben: Ein nicht gesetzter initialer Drawer war
  zuvor ein leerer Stringliteral und wurde nach Freigabe des ASL-Requesters
  faelschlich an `FreeVec()` uebergeben. Der Drawer ist nun `NULL`, solange
  kein eigener Speicher dafuer reserviert wurde.
- AmigaDOS-Dateifunktionen lesen und schreiben Textdateien. Lese-/Schreibfehler
  werden dem Nutzer mit DOS-Fehlernummer gemeldet; eingebettete Nullbytes
  werden als nicht unterstuetzte Binardatei abgewiesen.
- Bei ungespeicherten Aenderungen vor Neu, Oeffnen, Beenden und Fensterschluss
  kann der Nutzer Speichern, Verwerfen oder Abbrechen waehlen.
- `MUIA_Textinput_Changed` wird nach dem Laden, Speichern und Erzeugen eines
  neuen Dokuments zurueckgesetzt.
- Die Dateifunktionen sind in DEV- und PROD-Quelllisten aufgenommen.
- Der Build wird lokal geprueft; der Laufzeittest auf dem Pegasos2 steht noch
  aus.
- Betroffene Dateien: `src/avibe_file.c`, `inc/avibe_file.h`,
  `src/avibe_editor.c`, `src/avibe_menu.c`, `src/main.c`,
  `src/avibe_windows.c`, `inc/avibe_menu.h`, `inc/avibe_windows.h`,
  `Makefile`, `README.md` und `Tagebuch.md`.

### Dateipfad-Allokation korrigiert

- Beim Laden meldete der Dateidialog fälschlich, dass nicht genug Speicher
  fuer den Pfad vorhanden sei.
- Ursache war `AllocVecTags` mit `AVT_Type, MEMF_ANY`: Fuer `AVT_Type` sind
  ausschliesslich `MEMF_PRIVATE`, `MEMF_SHARED` und `MEMF_EXECUTABLE` gueltig.
- Die Pfad- und Dateipuffer verwenden jetzt `MEMF_PRIVATE`; die Datei-Lese-
  puffer ebenfalls, da sie nur im Anwendungstask benoetigt werden.
- Betroffene Dateien: `src/main.c`, `src/avibe_file.c`, `README.md` und
  `Tagebuch.md`.

### Grossen Dateiladevorgang getestet

- Eine Textdatei mit genau 6.000.000 Byte und 100.000 Zeilen wurde als
  Lasttest erstellt.
- Der Nutzer hat bestaetigt, dass die Anwendung die Datei auf dem Zielsystem
  ohne Probleme laedt und anzeigt.
- Verbleibende Tests fuer Dateioperationen sind leere Dateien, Schreib-/
  Lesefehler und die Rueckfrage bei ungespeicherten Aenderungen.
- Testdatei: `testdatei_6MB.txt`.

### Bearbeiten-Menue mit MUI-Editor verbunden

- Das obere Menue `Bearbeiten` enthaelt jetzt Rueckgaengig, Wiederholen,
  Ausschneiden, Kopieren, Einfuegen und Alles markieren.
- Jeder Eintrag ruft direkt die passende Methode des MUI-Textinput-Editors
  auf, statt eine eigene Bearbeitungslogik nachzubilden.
- Betroffene Dateien: `inc/avibe_menu.h`, `src/avibe_menu.c`, `src/main.c`,
  `README.md` und `Tagebuch.md`.

### Doppelte Einfuegeaktion im Bearbeiten-Menue korrigiert

- Der Nutzer meldete, dass Einfuegen ueber `Bearbeiten` den Zwischenablage-
  Inhalt doppelt einfuegte, waehrend das MUI-Editor-Popup einmal einfuegte.
- Bearbeitungsaktionen werden nun direkt als MUI-Benachrichtigungen an die
  jeweilige MUI-Textinput-Methode des Editors gesendet. Sie laufen nicht mehr
  erst ueber die Anwendungs-Rueckgabewertschleife.
- Betroffene Dateien: `src/main.c`, `README.md` und `Tagebuch.md`.
- DEV- und PROD-Builds liefen erfolgreich durch.
- Der Nutzer hat den Laufzeittest auf dem Pegasos2 bestaetigt: Einfuegen ueber
  `Bearbeiten` funktioniert jetzt sauber und fuegt den Inhalt nur einmal ein.

### Wechsel auf TextEditor.mcc begonnen

- Der `TextinputscrollObject` wurde durch eine eigene MUI-Custom-Class auf
  Basis von `TextEditor.mcc` ersetzt. Die Anwendung registriert die Klasse
  ueber `MUIA_Application_UsedClasses`.
- Kann `TextEditor.mcc` nicht geladen werden, erscheint ein Fehlerdialog; die
  Anwendung setzt den Start nicht ohne Editor fort.
- Der MCC-Editor verwendet Festbreitenschrift und No-Wrap. Eine vertikale
  Scrollleiste ist wie im TextEditor-Demo direkt neben dem MCC angeordnet.
- Die Hauptspalten haben auf den direkten Kindern der HGroup `MUIA_Weight`
  15:70:15. Die vertikalen
  Gewichte sind davon getrennt. Editor und Ausgabe erhalten beide die volle
  Breite der Mitte; ihre Hoehenaufteilung bleibt 75:25.
- Ein zwischenzeitlicher Versuch, die rechten Registerreiter durch
  Cycle-Wahlschalter/PageGroup und erzwungene Mindestbreiten zu ersetzen,
  fuehrte auf dem Zielsystem dazu, dass nur „Projekt“ sichtbar blieb. Die
  Aenderung wurde zurueckgenommen.
- Die Registergruppe ist wiederhergestellt; ihre Reiternamen sind auf „Fkt“,
  „Str“ und „Sym“ gekuerzt.
- Die Bilder zeigten die stark zusammengeschobene Mittelspalte. Die
  Spaltengewichte blieben bei `MUIA_Weight` 15:70:15 direkt an den drei
  Kindern der obersten HGroup.
- Explizite `MUIA_MinWidth`-Vorgaben liessen auf dem Pegasos2 nur noch die
  linke Projektspalte sichtbar werden und wurden entfernt.
- Laut MUI-Dokumentation werden die Mindest- und Maximalgroessen der Kinder
  beim Group-Layout beruecksichtigt; Gewichte bestimmen die Platzverteilung.
  `MUIA_Weight` allein verspricht daher kein exaktes Gesamtverhaeltnis bei
  unterschiedlichen natuerlichen Mindestgroessen.
- Der linke Platzhaltertext wurde auf „Dateien“ verkuerzt, damit auch sein
  Text-Minimum nicht unnoetig die Spaltenaufteilung beeinflusst.
- Nach erneuter Pruefung des lokalen TextEditor-Demos wird der MCC nun wie im
  Beispiel direkt in einer HGroup neben seiner vertikalen Prop-Scrollleiste
  angeordnet. Der zusaetzliche VGroup-Wrapper und der horizontale Prop-Slider
  wurden entfernt, da die Demo den Editor nur mit einer vertikalen Leiste
  verbindet und keinen weiteren Layout-Wrapper verwendet.
- Laden setzt `MUIA_TextEditor_Contents`. Speichern exportiert den Text mit
  `MUIM_TextEditor_ExportText` und gibt den MCC-Exportpuffer danach mit
  `FreeVec` frei. Der Aenderungsstatus und die Rueckfrage vor dem Verwerfen
  bleiben erhalten.
- Das Bearbeiten-Menue verwendet die MCC-ARexx-Befehle fuer Rueckgaengig,
  Wiederholen, Ausschneiden, Kopieren und Einfuegen. Alles markieren nutzt
  `MUIM_TextEditor_MarkText`.
- DEV- und PROD-Version wurden lokal kompiliert. Der Pegasos2-Laufzeittest
  bestaetigt jetzt: Alle Bereiche sind wieder sichtbar, der Editor ist breit
  genug und die Spaltenproportion 15:70:15 stimmt. Der Nutzer bestaetigte, dass
  der Aufbau funktioniert und gut aussieht. Dateifunktionen, Bearbeiten-Menue
  und 6-MB-Lasttest muessen mit dem neuen Editor noch weiter getestet werden.
- Betroffene Dateien: `inc/avibe_editor.h`, `src/avibe_editor.c`,
  `src/avibe_windows.c`, `src/main.c`, `README.md` und `Tagebuch.md`.

### Zeilennummern im Editor

- Unter `Einstellungen > Editor > Zeilennummern` wurde ein schaltbarer
  Nummernstreifen ergaenzt. Er besteht aus einem separaten, schreibgeschuetzten
  `TextEditor.mcc` neben dem Haupteditor; das bestehende Hauptlayout und die
  bestaetigte 15:70:15-Aufteilung bleiben unveraendert.
- Nach einem Absturz beim Einschalten mit einer 6-MB-Datei (rund 100.000
  Zeilen) wurde der Streifen umgebaut: Der Nummern-MCC enthaelt nur die gerade
  sichtbaren Zeilen statt einen Eintrag pro Dokumentzeile. Beim Scrollen wird
  der sichtbare Ausschnitt aktualisiert, beim Einblenden beziehungsweise bei
  geaenderter Zeilenzahl der Nummernbereich neu berechnet.
- Fuer Zeilenzahl und erste sichtbare Zeile nutzt die Implementierung
  `MUIA_TextEditor_Prop_Entries` und `MUIA_TextEditor_Prop_First`; beide sind
  laut lokaler MCC-Dokumentation veraltet. Die tatsaechliche Zeilenzahl wird
  nun aus dem exportierten Text gezaehlt, sodass auch eine abschliessende
  Leerzeile nach einem Zeilenumbruch eine eigene Nummer bekommt. Fuer die
  Benachrichtigung und Scrollsynchronisierung bleibt mangels dokumentierter
  Alternative die MCC-Schnittstelle in Verwendung.
- DEV- und PROD-Builds des speicherschonenden Aufbaus sind lokal erfolgreich.
  Der Pegasos2-Test mit der 6-MB-Datei steht noch aus. Zu pruefen sind
  Ein-/Ausblenden, Scrollsynchronisierung sowie Nummernaktualisierung bei
  Einfuegen, Loeschen, Laden und Neu.
- Beim Pegasos2-Test meldete die Scrollsynchronisierung wiederholt einen
  Aktualisierungsfehler; mit der 6-MB-Datei trat ausserdem ein Absturz auf.
  Die Zeilenzahl wird jetzt beim Laden aus dem vorhandenen Eingabepuffer
  ermittelt und nur nach Inhaltsaenderungen neu exportiert. Beim Scrollen
  werden ausschliesslich die sichtbaren Nummern aktualisiert. Ein temporaer
  leerer sichtbarer Bereich wird als noch nicht renderbar behandelt, nicht als
  Fehler.
- Ein weiterer Pegasos2-Test zeigte falsche Scrollnummern: `Prop_First` wurde
  faelschlich als Zeilenindex statt als Pixeloffset verwendet. Die erste
  sichtbare Zeile wird nun durch Division durch `Prop_DeltaFactor` (Zeilenhoehe)
  berechnet. TextEditor.mcc liefert Positions-/Scrollwerte, bietet aber keinen
  automatischen Nummernrand; dieser bleibt eine separate MCC-Ansicht.

### Projektbaum mit NListtree

- Den bisherigen Textplatzhalter in der linken Projektspalte durch
  `NListtree.mcc`, eingebettet in `NListview.mcc`, ersetzt. Die Projektansicht
  ist vorerst bewusst leer; Projektordner, Dateisystemzugriff und
  Oeffnen-Aktionen bleiben spaeteren Arbeitsschritten vorbehalten.
- `NList.mcc`, `NListview.mcc` und `NListtree.mcc` wurden in
  `MUIA_Application_UsedClasses` aufgenommen.
- DEV-/PROD-Build und Pegasos2-Laufzeitpruefung stehen noch aus.

### Suche und Ersetzen

- Die bisherigen leeren Menuepunkte wurden mit den TextEditor.mcc-Methoden
  `MUIM_TextEditor_Search` und `MUIM_TextEditor_Replace` verbunden.
- `Suchen...` und `Ersetzen...` oeffnen einen eigenen MUI-Dialog mit Suchtext,
  Ersetzungstext, Rueckwaertssuche, Umbruch am jeweils anderen Dokumentende,
  Gross-/Kleinschreibung und den TextEditor.mcc-Suchmodi Normal/DOS-Muster.
  `Weitersuchen` nutzt Suchtext und Optionen der letzten erfolgreichen Suche.
  Ersetzen arbeitet am markierten Treffer; nach einem Ersetzen wird der
  naechste Treffer markiert. Suche in Auswahl, ganze Woerter und Regex sind
  noch nicht enthalten.
- Der Suchdialog und die Methoden wurden lokal gebaut, der Laufzeittest auf dem
  Pegasos2 steht noch aus. Ersetzen aller Treffer ist vorerst nicht enthalten.

## 13.10.2026

### Zeilennummern: Scrollleiste und Cursortasten

- Beim Ziehen der Scrollleiste blieb der Nummernstreifen stehen: TextEditor.mcc
  gibt die Leistenposition intern per `MUIM_NoNotifySet` an den Editor weiter,
  sodass die Benachrichtigung auf `MUIA_TextEditor_Prop_First` nie ausgeloest
  wurde. Die Scrollleiste meldet ihre Position jetzt zusaetzlich an den Editor
  zurueck (`src/avibe_editor.c`, `AvibeEditorCreate`).
- Beim Scrollen mit den Cursortasten zeigte der Streifen eine um eins zu
  niedrige Zeilennummer. Neu: `AvibeEditorSyncLineNumbers()` vergleicht nach
  jedem Durchlauf der Ereignisschleife die erste sichtbare Zeile mit dem zuletzt
  gezeichneten Stand und zeichnet nur bei Abweichung neu (`src/main.c`,
  `src/avibe_editor.c`, `inc/avibe_editor.h`).
- Pegasos2-Test mit der 6-MB-Datei: Cursortasten und Scrollleiste bestaetigt.

### Zeilennummern: Spaltenbreite

- Bei der 6-MB-Datei (100.000 Zeilen) waren sechsstellige Nummern abgeschnitten
  (`10000` statt `100000`), weil der Nummernstreifen nur 5 Zeichen breit war.
  `MUIA_TextEditor_Columns` ist nur beim Erzeugen setzbar und steht jetzt auf 7
  (bis 9.999.999 Zeilen). Auf dem Pegasos2 bestaetigt. Ein scheinbarer Versatz
  um 1 stammte von einer doppelten Zeile in der Testdatei, nicht vom Zaehler.

### Versionsnummer zentral in avibe_version.h

- Die Programmversion steht jetzt nur noch in `inc/avibe_version.h`
  (`AVIBE_VERSION_MAJOR`, `AVIBE_VERSION_MINOR`, `AVIBE_VERSION_DATE`). Daraus
  entsteht `AVIBE_VER_STRING` (`$VER: Avibe_Coder 0.1 (13.10.2026)`), den
  `src/main.c` fuer `MUIA_Application_Version` verwendet.
- Zum Aendern der Version nur diese Header-Datei anpassen. Der Makrotest lief
  lokal mit dem Host-Compiler; ein AmigaOS-Build steht aus.

### Aboutbox (Hilfe > Ueber Avibe Coder)

- Der Menuepunkt `Hilfe > Ueber Avibe Coder...` oeffnet jetzt eine `Aboutbox.mcc`
  (MUI5, Unterklasse von `MUIC_Window`, nicht modal). Menue-ID
  `AVIBE_MENU_ABOUT`, Fenster-Erzeugung in `AvibeCreateAboutWindow()`
  (`src/avibe_windows.c`).
- Die Aboutbox liest Name, Version, Autor, Copyright und Beschreibung aus den
  `MUIA_Application_#?`-Attributen. Die Werte stehen zentral in
  `inc/avibe_version.h` (`AVIBE_AUTHOR`, `AVIBE_COPYRIGHT`,
  `AVIBE_DESCRIPTION`, `AVIBE_VER_STRING`) und werden in `src/main.c` gesetzt.
  Das Copyright-Zeichen ist ISO Latin1 (`\251`).
- Die Klasse ist optional: das Fenster wird nach dem Erzeugen der Anwendung per
  `OM_ADDMEMBER` angefuegt. Fehlt `Aboutbox.mcc`, startet Avibe Coder trotzdem
  und zeigt beim Menuepunkt eine Meldung. Sie steht bewusst nicht in
  `MUIA_Application_UsedClasses`.
- Der Nutzer hat am 13.10.2026 auf dem Pegasos2 bestaetigt, dass der Build mit
  `<mui/Aboutbox_mcc.h>` funktioniert und die Aboutbox ueber das Menue
  geoeffnet wird.

### Nachfrage beim Beenden des Programms

- Beim Beenden (Menue `Projekt > Beenden`, Schliessknopf des Fensters,
  Ctrl-C) wird jetzt `AvibeConfirmQuit()` in `src/main.c` verwendet:
  - Dokument geaendert: "Sollen die Aenderungen gespeichert werden?" mit
    `Ja`, `Nein` und `Abbrechen`. `Ja` speichert (bei einem Dokument ohne Pfad
    ueber den Speichern-Dialog) und fuehrt danach ebenfalls zur
    Beenden-Nachfrage; wird der Dialog abgebrochen oder das Speichern
    schlaegt fehl, bleibt das Programm offen.
    `Nein` fuehrt zur Beenden-Nachfrage. `Abbrechen` bleibt im Programm.
  - Dokument unveraendert: direkt die Beenden-Nachfrage
    ("Soll Avibe Coder beendet werden?" mit `Beenden` und `Abbrechen`).
- `Neu` und `Oeffnen...` verwenden weiterhin `AvibeConfirmReplace()`
  (Speichern / Verwerfen / Abbrechen).
- Lokal nicht gebaut; Pegasos2-Test steht aus.
- Die Anzeige des Dateizustands (Statuszeile "Geaendert"/"Unveraendert" und
  Fenstertitel mit `*`) war bereits mit dem Commit `adbf501` vorhanden.

## 14.10.2026

### Aenderungszustand wurde nicht erkannt (Statuszeile und Titel)

- Statuszeile ("Geaendert"/"Unveraendert") und Fenstertitel (`*`) zeigten den
  Aenderungszustand nicht. Wahrscheinliche Ursache: `AvibeEditorIsChanged()`
  und eine Stelle in `src/main.c` lasen `MUIA_TextEditor_HasChanged` per
  `get()` in eine `BOOL`-Variable. `get()` schreibt 32 Bit, `BOOL` ist unter
  AmigaOS 4 nur 16 Bit breit; auf dem Big-Endian-PPC landet dann die obere
  Haelfte (0) in der Variablen und der Zustand liest sich immer als FALSE.
- Beide Stellen verwenden jetzt `ULONG`; `AvibeEditorIsChanged()` liefert
  `changed != FALSE`. Das betrifft auch die Rueckfragen beim Neu/Oeffnen/
  Beenden, die denselben Aufruf nutzen.
- Lokal nicht gebaut; Pegasos2-Test steht aus.

## 15.10.2026

### AvibeEditor.mcc: eigene Editor-Klasse mit Zeilennummernrand (Branch avibe-editor-mcc)

- Wunsch: eine saubere Loesung fuer Zeilennummern, die der Editor selbst
  mitbringt. TextEditor.mcc kennt sie nicht. Entscheidung: Fork von
  TextEditor.mcc (LGPL 2.1, Stand `ceef9b7`) als eigene Klasse
  `AvibeEditor.mcc` im Ordner `editor_mcc/`; das System-TextEditor.mcc bleibt
  unveraendert. Die Aenderungen sind in `editor_mcc/AVIBE-CHANGES.md`
  beschrieben.
- Der Rand ist Teil des Objekts: `MUIA_AvibeEditor_LineNumbers` und
  `MUIA_AvibeEditor_LineNumberDigits`. Die Textgeometrie rechnet mit
  `TLEFT(data)` und `TWIDTH(data)`; der Rand wird in `DrawGutter()` gezeichnet,
  nach jedem vollen Neuzeichnen und nach `DumpText()`, sofern sich die erste
  sichtbare Zeile, der Scrollversatz oder die Zeilenzahl geaendert haben.
- Die Anwendung nutzt weiter TextEditor.mcc mit dem zweiten Editor als
  Nummernstreifen. Erst wenn die neue Klasse auf dem Pegasos2 gebaut und
  getestet ist, wird die Anwendung umgestellt (zweiter Schritt).
- Nicht gebaut und nicht getestet (keine AmigaOS-Toolchain im Arbeitsbereich).

## 2026-10-15 – Zeilenende (LF/CRLF/CR)

- Beim Oeffnen wird das Zeilenende der Datei erkannt (haeufigste Art gewinnt, bei Mischformen Hinweis "(gemischt)") und in der Statuszeile angezeigt.
- Beim Speichern wird dieses Zeilenende wieder geschrieben (CRLF/CR statt immer LF). Gemischte Dateien werden dabei auf die haeufigste Art vereinheitlicht. Neue Dokumente verwenden LF.
- Logik auf dem Host getestet; Build und Test auf der Pegasos2 stehen aus.
## 2026-10-15 – Menue "Ansicht"

- Neues Menue "Ansicht" zwischen "Suchen" und "Projekt".
- "Zeilennummern" (ein/aus) ist von Einstellungen > Editor nach Ansicht umgezogen; das Untermenue "Editor" ist entfallen. Funktion unveraendert (gleiche Menue-ID).
- "Leerzeichen und Tabs anzeigen" ist als Menuepunkt angelegt, aber noch deaktiviert, weil der Editor die Anzeige noch nicht kann (naechster Schritt).
- Nicht gebaut/getestet (kein Cross-Compiler im Workspace).

### Anwendung auf AvibeEditor.mcc umgestellt (Branch avibe-editor-integration)

- Build von `AvibeEditor.mcc` auf dem Zielrechner erfolgreich (nur Warnungen
  aus dem Originalcode). `main` enthaelt den Fork seit dem Pull Request #1.
- `src/avibe_editor.c`: Die Klasse leitet jetzt von `MUIC_AvibeEditor` ab;
  `AvibeEditorCreate()` erzeugt nur noch einen Editor (kein zweiter Editor als
  Nummernstreifen). Neu: `AvibeEditorSetLineNumbers()` und
  `AvibeEditorGetLineNumbers()`. Entfernt: Streifen-Rendering, Zeilenzaehlung per
  Export, `AvibeEditorSyncLineNumbers()`, die Rueckmeldung der Scrollleiste.
- `src/main.c` (nach Absprache): Variable `lineNumbers`, Prop_First-
  Benachrichtigung, die Menuezweige `SCROLL`/`REFRESH_LINE_NUMBERS`, der
  Streifenabgleich in der Schleife und der Entprell-Timer (`timer.device`)
  entfallen. `TOGGLE_LINE_NUMBERS` setzt das Attribut am Editor. Klassenname
  in `usedClasses` und in den Fehlermeldungen ist `AvibeEditor.mcc`.
- `src/avibe_windows.c`, `src/avibe_document.c`, `inc/*.h`: `lineNumbers`-
  Parameter und -Aufrufe entfernt; die Menue-IDs 17 und 18 sind frei.
- `editor_mcc/mcc/MixedFunctions.c`: `DrawGutter()` passt die Randbreite
  selbst an, wenn die Zeilenzahl eine Ziffer mehr braucht (z. B. beim Tippen
  ueber 9999 Zeilen).
- Lokal nicht gebaut (keine AmigaOS-Toolchain im Arbeitsbereich); Klammerbilanz
  und Verweise per Suche geprueft. Pegasos2-Test steht aus.

## 2026-10-15 – Speichern grosser Dateien

- `AvibeFileWrite` schreibt jetzt in 256-KB-Bloecken statt 4 KB (6 MB: ca. 24 statt ca. 1500 DOS-Write-Aufrufe; v.a. auf Netzlaufwerken/Samba deutlich schneller).
- Nicht auf Hardware getestet. Hinweis: `AvibeEditor.mcc` bitte mit `make OS=os4 DEBUG=` (Release) bauen, der Standard-Build ist ein -O0-Debug-Build mit Speicher-Tracking.

## 2026-10-16 – Leerzeichen und Tabs anzeigen

- Neuer Branch `feature-whitespace`: enthaelt den Integrations-Branch (App nutzt `AvibeEditor.mcc`), Zeilenende, Menue Ansicht und den Speicher-Fix.
- `AvibeEditor.mcc`: neues Attribut `MUIA_AvibeEditor_ShowWhitespace`; `DrawWhitespace()` legt nach dem Zeichnen jeder Zeile Punkte (Leerzeichen) und Pfeile (Tabs) darueber. Nur Anzeige, Text bleibt unveraendert.
- App: `MUIA_TextEditor_ConvertTabs` ist aus, Tabs bleiben echte Tab-Zeichen (Laden, Tab-Taste, Speichern). Menuepunkt `Ansicht > Leerzeichen und Tabs anzeigen` ist aktiv.
- Nicht gebaut und nicht getestet (kein Cross-Compiler im Workspace). Der MCC muss neu gebaut und nach `MUI:Libs/MUI/` kopiert werden (`make OS=os4 DEBUG=`).

HEAD
## 2026-10-16 – Makefile des MCC: Release als Standard

- `editor_mcc/mcc/Makefile`: Standard ist jetzt ein Release-Build (`-Os -fomit-frame-pointer`, ohne `-DDEBUG`). Der Debug-Build (`-O0 -DDEBUG` mit Speicher-Tracking) wird mit `make OS=os4 debug` gebaut (loescht vorher die Objekte); danach `make OS=os4 clean` fuer den Release-Bau.
- `-fno-strict-aliasing` (gegen die Warnung in `PasteClip`/`ContainsLines`) und `-Wno-cast-function-type` (Hook-Casts aus SDI_hook.h) ergaenzt. Gemessen am 15.10.2026: Release mit `-Os` ca. 181 KB, Debug-Build ca. 407 KB.
- Nicht gebaut (kein Cross-Compiler im Workspace); Dry-Run mit `make -n` geprueft.

## 2026-10-17 – Code-Folding Stufe 1

- Branch `folding-stufe1`: Attribut `MUIA_AvibeEditor_Folding`, Menue `Ansicht > Code-Folding`, Faltsymbole im Rand, Klick klappt Klammerbloecke und `region`-Bloecke ein/aus, Kopfzeile mit `...`-Box, echte Zeilennummern im Rand, Cursor ueberspringt versteckte Zeilen.
- Aendern in/neben einem eingeklappten Block sowie Markieren, Einfuegen, Undo/Redo klappen alle Bloecke auf (`FoldEditGuard()`), damit versteckte Zeilen nicht aus dem Tritt geraten. Tippen weit entfernt davon laesst Faltungen stehen.
- Noch offen (Stufe 2/3): Einrueckungsbloecke, Alles ein-/ausklappen, Suchtreffer klappt auf, Statuszeile/Cursor-Attribute bei Faltungen, feinere Regeln beim Aendern.
- Nicht gebaut und nicht getestet (kein Cross-Compiler im Workspace). MCC neu bauen (`make OS=os4`) und nach `MUI:Libs/MUI/` kopieren, dann die App mit `make dev`.

## 2026-10-17 – Folding: Mausscrollen und Mauszeiger

- Beim Scrollen mit der Maus (Scrollbalken, Mausrad) wird der Rand (Zeilennummern und Faltsymbole) jetzt nach dem Verschieben ausserhalb der Clipping-Region neu gezeichnet (`DrawGutter(data, TRUE)` in `GetSetAttrs.c`, Fall `Prop_First`). Ursache der stehenbleibenden Zeilennummern ist vermutet, nicht bestaetigt.
- Neuer Mauszeiger ("Hand") ueber einem Faltsymbol (`SetFoldPointer()` in `Pointer.c`, `FoldPointerOver()` in `Folding.c`). Dafuer wird bei eingeschaltetem Folding das Ereignis `IDCMP_MOUSEMOVE` abonniert (`FoldUpdateEvents()`). Der Zeiger funktioniert nur, wenn das SDK `POINTERTYPE_HAND` oder `POINTERTYPE_LINK` kennt; sonst bleibt der Zeiger unveraendert.
- Nicht gebaut/getestet.

## 2026-10-17 – Code-Folding Stufe 2

- Branch `folding-stufe2` (aufbauend auf `folding-stufe1`).
- `FoldRevealLine()`: klappt den Block auf, der eine Zeile versteckt. Aufgerufen bei Suchtreffern (`SimpleMarkText()` in `Search.c`), beim Setzen der Cursorposition (`MUIA_TextEditor_CursorY`) und bei `GotoBookmark()`.
- `FoldEditGuard()` verfeinert: Eine Auswahl klappt nur noch dann alle Bloecke auf, wenn sie selbst oder ihre Nachbarzeilen eine Kopfzeile oder versteckte Zeile enthalten (vorher: jede Auswahl). So bleibt Ersetzen nach einer Suche mit Faltungen moeglich.
- Neues Lese-Attribut `MUIA_AvibeEditor_FoldedBlocks`; die Statuszeile zeigt `n gefaltet`, wenn Bloecke eingeklappt sind. Die Zeilennummer in der Statuszeile ist bereits die echte (nicht die sichtbare) Zeile.
- Nicht gebaut/getestet (kein Cross-Compiler im Workspace).

## 2026-10-17 – Folding immer aktiv

- Der Menueeintrag `Ansicht > Code-Folding` entfaellt; der Editor wird mit `MUIA_AvibeEditor_Folding, TRUE` erzeugt. Das Attribut und `AvibeEditorSetFolding()` bleiben erhalten.
- Rueckmeldung Stufe 2: Aufklappen bei Suchtreffern funktioniert beim Test nicht; Ursache wird noch gesucht (Quelltext sieht korrekt aus, nicht gebaut).
HEAD
folding-stufe2


## 2026-10-18 – Code-Folding Stufe 3

- Branch `folding-stufe3` (aufbauend auf `folding-stufe2`). Stufe 1 und 2 sind auf der Pegasos2 getestet; die Suchprobleme lagen vermutlich an einer alten MCC.
- Einrueckungsbloecke: `IndentFoldable()` (Kopfzeile, wenn die naechste nicht leere Zeile tiefer eingerueckt ist; hoechstens 16 Leerzeilen Vorausschau), `FoldRange()` faellt auf Einrueckung zurueck, wenn weder Marker noch Klammerblock passen. Zeilen, die auf `;` oder `,` enden, sind keine Kopfzeilen (Fortsetzungszeilen in C).
- `FoldBlock()` (Flags setzen ohne Neuzeichnen) aus `FoldAt()` herausgeloest; `FoldAll()` faltet die aeusserste Ebene mit einem einzigen Neuzeichnen (sonst waere es bei 100.000 Zeilen O(n*Bloecke)).
- Neue Methoden `MUIM_AvibeEditor_FoldAll` (0x70) und `MUIM_AvibeEditor_UnfoldAll` (0x71); Menue `Ansicht > Alles einklappen` / `Alles ausklappen`.
- Nicht gebaut/getestet (kein Cross-Compiler im Workspace).
folding-stufe3

## 2026-10-18 – Mehrere Dokumente (Reiter)

- Branch `mehrere-dokumente`. Neues Modul `avibe_workspace.c/.h`: Dokumentliste, Reiterleiste (`tabsGroup`), Seitenwechsler (`pageGroup`, ein `AvibeEditor` pro Dokument), Oeffnen/Neu/Schliessen/Alle speichern, Reiterwechsel per Klick und Menue, Rueckfrage beim Beenden pro Dokument.
- `avibe_document.c` arbeitet jetzt mit `struct AvibeDocument` (Pfad, Zeilenende, Editor, Reiter) statt mit globalem Zustand; `AvibeDocumentOpen/New/ConfirmQuit` entfallen (Logik im Workspace).
- Bearbeiten-Menue (Undo, Redo, Ausschneiden, Kopieren, Einfuegen, Alles markieren) laeuft jetzt ueber die Hauptschleife und wirkt auf den Editor des aktiven Dokuments (vorher feste Notify-Verbindung an den einen Editor).
- Dieselbe Datei wird nur einmal geoeffnet (`AvibeFileIsSame()` mit `SameLock`).
- Sitzung merken: `ENVARC:AvibeCoder.session`.
- Reiter-IDs: `AVIBE_ID_TAB_SELECT` (100) / `AVIBE_ID_TAB_CLOSE` (200) plus Slot (0..31).
- Nicht gebaut und nicht getestet auf dem Zielsystem. Mit gcc und selbstgebauten Stub-Headern wurden nur `avibe_workspace.c` und `avibe_document.c` auf Syntaxfehler geprueft.

- Rueckmeldung Test: `Neu` legte zwei Reiter an, weil Menue-Ausloeser doppelt ankommen. Neu, Dokument schliessen und Naechstes/Vorheriges verwerfen jetzt ein unmittelbares zweites Ereignis (`AvibeDrainAfterDialog`). Unbenannt-Nummern: kleinste freie Zahl statt laufendem Zaehler; Dateinamen in Reitern werden auf 24 Zeichen gekuerzt.
- Rueckmeldung Test: Mit 9 offenen Reitern friert die Anwendung ein. Vermutung: Die Mindestbreite der Reiterleiste wuchs mit jedem Reiter ueber die Fensterbreite. Die Reiterleiste liegt jetzt in einer Scrollgroup mit horizontaler Scrollleiste (`MUIA_Scrollgroup_FreeHoriz`, AutoBars), ihre Mindestbreite haengt nicht mehr von der Zahl der Reiter ab. Ursache nicht bestaetigt.
- Rueckmeldung Test: Einfuegen aus der Zwischenablage fuegte den Text zweimal ein, weil das Menue-Ereignis doppelt ankam (seit die Bearbeiten-Befehle ueber die Hauptschleife laufen). Rueckgaengig, Wiederholen, Ausschneiden, Kopieren, Einfuegen, Alles markieren und Weitersuchen verwerfen jetzt ein unmittelbares zweites Ereignis (`AvibeDrainAfterDialog`). Ob die Ursache das doppelte Menue-Ereignis ist, ist nicht bestaetigt.

## 2026-10-18 – Shell im Reiter Terminal (Weg A)

- Branch `terminal-shell`. Neues Modul `avibe_shell.c/.h`: Befehlszeile mit Live-Ausgabe im Reiter "Terminal (Shell)".
- Ablauf: Eingabe (Unterklasse von String.mui mit Pfeil hoch/runter fuer den Verlauf und Ctrl-C) -> ReturnID `AVIBE_ID_SHELL_RUN` -> Hauptprogramm startet einen Hilfsprozess. Der Hilfsprozess oeffnet eine `PIPE:`, startet den Befehl mit `SystemTags` (asynchron, Ausgabe = Pipe, Eingabe = `NIL:`, Ordner = Ordner des aktiven Dokuments) und liest die Pipe bis zum Ende. Daten gehen ueber einen Puffer (Semaphore) und ein Signal an die Hauptschleife (`Wait()` um die Signalmaske erweitert).
- Abbrechen: Der Befehlsprozess wird ueber `NP_Name` benannt und per `FindTask()` gefunden, dann Ctrl-C. Wird er nicht gefunden, meldet die Shell das.
- Eingebaut: `cd`, `cls`/`clear`. Ausgabe wird von Escape-Folgen befreit und bei 5000 Zeilen gekuerzt.
- Beim Beenden mit laufendem Befehl: Abbruch, bis zu 3 Sekunden warten, sonst gibt der Hilfsprozess den Lauf selbst frei.
- Geaendert: `src/main.c` (Init, Layout-Parameter, Signalmaske, ReturnIDs, Aufraeumen), `src/avibe_windows.c/.h` (Layout-Parameter `shell`), Root-`Makefile` (`src/avibe_shell.c`).
- Nicht gebaut/getestet (kein Cross-Compiler im Workspace). Unsicher: `NP_Name` bei `SystemTags` (Abbruch), `PIPE:`-Verhalten beim Oeffnen von Schreib- und Leseende im selben Prozess.

- Rueckmeldung Build: `CurrentDir` und `Examine` sind im OS4-SDK nicht verfuegbar (Linkfehler). Ersetzt durch `SetCurrentDir` und `ExamineObjectTags(EX_FileLockInput)` mit `EXD_IS_DIRECTORY`; `strncpy`-Warnungen durch `snprintf` ersetzt. Nicht erneut gebaut.

## 2026-10-19 – Suchen in Dateien

- Branch `suchen-ueberall`. Neues Modul `avibe_findall.c/.h`: eigenes Fenster `Suchen in Dateien` (Menue Suchen), Bereich offene Dokumente oder Dateien auf Platte (Ordner, Dateimuster, Unterordner), `Alle suchen` und `Alle ersetzen`.
- Trefferliste (NList) im Reiter `Ausgaben`; Doppelklick springt zum Treffer (`MUIA_TextEditor_CursorY/CursorX`), Dateien auf Platte werden dabei ueber `AvibeWorkspaceOpenPath` geoeffnet. Neu: `AvibeWorkspaceActivateDocument`.
- Ordnerdurchlauf mit `ObtainDirContextTags`/`ExamineDir`, Dateimuster mit `ParsePatternNoCase`.
- Ersetzen: zuerst zaehlen und nachfragen. Offene Dokumente ueber `MUIM_TextEditor_Search`/`Replace` (rueckgaengig machbar, Anzahl der Schleifendurchlaeufe auf die gezaehlten Treffer begrenzt), Dateien auf Platte im Speicher ersetzt und mit `.bak`-Kopie geschrieben. DOS-Muster nur beim Suchen.
- Geaendert: `src/main.c` (Menue, Fenster, ReturnIDs, Aufraeumen), `src/avibe_windows.c/.h` (Layout-Parameter `findAll`, Reiter `Ausgaben`), `src/avibe_menu.c`, `inc/avibe_menu.h`, Root-`Makefile`.
- Nicht gebaut/getestet (kein Cross-Compiler im Workspace).

- Rueckmeldung erster Test: lief gut. Aenderungen: (1) Der alte Suchen/Ersetzen-Dialog entfaellt samt `avibe_search.c/.h`, `Weitersuchen` und der Ereignis-ID `AVIBE_MENU_EDITOR_CHANGED`; das Menue hat nur noch `Suchen und Ersetzen...` (F). (2) Neuer Bereich `Aktuelles Dokument` (Vorgabe). (3) Ordner ueber einen Dateidialog (Popasl, nur Ordner). Return im Suchfeld startet `Alle suchen`.
- Geaendert: `src/main.c`, `src/avibe_menu.c`, `inc/avibe_menu.h`, `src/avibe_windows.c/.h`, `src/avibe_workspace.c`, Root-`Makefile`.
- Nicht gebaut/getestet.

## 2026-10-19 – Regulaere Ausdruecke

- Branch `regex-suche` (aufbauend auf `suchen-ueberall`). Neue Engine `avibe_regex.c/.h`: Uebersetzung in ein kleines Programm, Backtracking mit Heap-Stapel (keine Rekursion), Schrittgrenze gegen Endlosschleifen wie `(a*)*b`. Test `tests/regex_test.c` laeuft auf dem Entwicklungsrechner (hier bestanden, auch mit AddressSanitizer).
- Suchfenster: Suchmodus als Auswahl `Normal` / `Regulaerer Ausdruck` / `DOS-Muster (nur Suchen)` statt der Checkbox. Treffer, Zaehlung und Ersetzen laufen ueber eine gemeinsame Funktion (`AvibeNextMatch`); Ersetzungstext mit `$1`..`$9`, `$&`, `\n \t`.
- Ersetzen in offenen Dokumenten im Regex-Modus: ganzer Text wird neu gebaut und in einem Schritt eingesetzt (`MarkText All` + `Replace`), nicht ueber die Editor-Suche (die kennt keine Regex).
- Nicht gebaut/getestet auf dem Zielsystem; nur die Engine ist hier getestet.

## 2026-10-19 – Testversion 0.2

- Branch `release-0.2`. Version 0.2 (19.10.2026) in `inc/avibe_version.h`.
- Neu: `avibe_check.c/.h` prueft beim Start die benoetigten MUI-Klassen (`MUI_GetClass`/`MUI_FreeClass`) und zeigt bei fehlenden Klassen ein Hinweisfenster; sonst keine Anzeige.
- Neu: `make release` baut einen DEV-Build mit Log `PROGDIR:Avibe_Coder.log` und stellt Programm, `AvibeEditor.mcc`, `LIESMICH.txt` (`dist/`) und `COPYING` in `release/Avibe_Coder_0.2/` zusammen, optional als `.lha`. `release/` steht in `.gitignore`.
- Logzeile beim Start nennt jetzt die Version.
- In `dist/LIESMICH.txt` sind Kontakt und Lizenz noch Platzhalter (`<<...>>`) und vor der Verteilung zu ergaenzen.
- Nicht gebaut/getestet. Unsicher: `MUI_GetClass`/`MUI_FreeClass` im OS4-SDK.

- Rueckmeldung Build: `IPTR` ist im SDK nicht deklariert (-> `ULONG`); `MUI_GetClass`/`MUI_FreeClass` melden nur `deprecated` (Warnung lokal unterdrueckt). `TextEditor.mcc` wird nicht mehr benoetigt: die Shell-Ausgabe nutzt `AvibeEditor.mcc` (ohne Faltung und Zeilennummern), die Klasse ist aus Klassenpruefung und `usedClasses` entfernt. Die Einstellungen kommen weiterhin aus `TextEditor.mcp`, falls installiert.
- Nicht gebaut/getestet.

- Rueckmeldung Build: `make dev` laeuft ohne Fehler und ohne Warnungen durch. `make release` brach ab, weil Debian-`lhasa` keine Archive erzeugen kann (`lha -ao5` unbekannt). Das Packen ist jetzt nicht mehr fatal: erst `lha`, sonst `zip`, sonst Hinweis. Nicht erneut gebaut.


- Ueber-Fenster: Die Danksagung nannte noch `TextEditor.mcc` als eigene Zeile. Jetzt steht dort `AvibeEditor.mcc (abgeleitet von TextEditor.mcc, LGPL)`, damit niemand glaubt, die Klasse sei noetig. Nur Text, nicht gebaut.

- Logpfad geprueft: `make dev` schreibt `Avibe_Coder_<Zeitstempel>.log` relativ zum Startordner (Shell-Verzeichnis), `make release` nutzt `PROGDIR:Avibe_Coder.log` (Ordner des Programms, egal von wo gestartet). Das Log wird vor der Klassenpruefung geoeffnet, Fehler dort stehen also drin. Neu: das Log des vorigen Starts wird als `.log.old` aufgehoben (sonst ueberschreibt der Neustart nach einem Absturz die Ursache). Ist der Ordner schreibgeschuetzt, entsteht still kein Log (in LIESMICH vermerkt). Nicht gebaut.

- Rueckmeldung Build: `DOSIFace` hat kein `DeleteFile`, sondern `Delete` (OS4-Name). Korrigiert. `Rename` war nicht bemaengelt. Nicht erneut gebaut.

- Ueber-Fenster: Der Zusatz "(abgeleitet von TextEditor.mcc, LGPL)" ist raus, dort steht nur noch `AvibeEditor.mcc`. Grund: der Editor wird weiter umgebaut und soll als eigene Klasse auftreten. Der LGPL-Hinweis und der Verweis auf die Herkunft bleiben in `dist/LIESMICH.txt` und `editor_mcc/COPYING` (Pflicht der Lizenz). Nur Text, nicht gebaut.

## 2026-10-19 – Editor ohne TextEditor.mcp

- Branch `editor-eigene-config` (aufbauend auf `release-0.2`, weil dort noch nicht gemergt).
- Grund: Avibe soll `TextEditor.mcc` und `TextEditor.mcp` nicht mehr erwaehnen oder voraussetzen muessen; der Editor wird weiter umgebaut.
- `mcp/TextEditor_mcp.h` -> `mcc/avibe_config.h`; Konfigurations-IDs `MUICFG_TextEditor_*` -> `MUICFG_AvibeEditor_*` mit neuen Werten `0xad000a50..6f` (keine Wechselwirkung mehr mit Einstellungen von `TextEditor.mcp`), Standardwerte `CFG_AvibeEditor_*_Def`.
- `library.c`: `used_mcps` ("TextEditor.mcp") entfernt. `InitConfig.c`/`private.h`: Pruefung `ConfigVersion`/`CONFIG_VERSION` und das Requester-Fenster "TextEditor.mcc Warning" entfernt. `Debug.c`: Startmeldung nennt AvibeEditor.mcc. Makefile: `-I../mcp` entfernt.
- Folge: ohne eigene Prefs-Seite gelten Standardwerte (Tabbreite 4, Standardfarben, Systemschrift, Standardtasten). Die Einstellungen aus `TextEditor.mcp` (Farben, Tasten) wirken nicht mehr. `LIESMICH.txt` angepasst.
- Unveraendert: API-Namen `MUIA/MUIM/MUIV_TextEditor_*` und das Importformat fuer Clip-Daten von TextEditor.mcc; LGPL-Hinweise bleiben.
- Nicht gebaut/getestet: bitte `make dev` und den Editor pruefen (Farben, Tabbreite, Tasten, Zeilennummern).

## 2026-10-20 – Einstellungsfenster Stufe 1

- Branch `editor-eigene-config`. Neues Modul `avibe_prefs.c/.h`: Struktur `AvibePrefs`, Laden/Speichern (`ENVARC:AvibeCoder.prefs`), Umwandlung in `struct AvibeEditorSettings`, Fenster nach Skizze (Titel, Seitenliste Allgemein/Editor/Development, Knoepfe Anwenden/Speichern/Zuruecksetzen).
- MCC: neues Attribut `MUIA_AvibeEditor_Settings` (`TextEditor_Dummy + 0x65`) und `ConfigItem()` in `InitConfig.c`: die Werte der Anwendung gehen den MUI-Einstellungen vor (Tabbreite, Cursorbreite, Blinken, Schrift, Text-/Hintergrund-/Auswahlfarbe).
- App: `AvibeEditorCreate` und die Shell-Ausgabe uebergeben die Einstellungen; `AvibeApplyPrefs()` in `main.c` setzt sie an allen Editoren und baut das Hauptfenster durch Schliessen/Oeffnen neu auf; Menuepunkt "Einstellungen..." (`AVIBE_MENU_PREFS` 37), ReturnIDs 320-324.
- Nicht gebaut/getestet (kein Amiga-Compiler hier). `LIESMICH.txt` ergaenzt.

- Shell mit eigenen Einstellungen: neue Seite "Shell" im Einstellungsfenster (Reihenfolge Allgemein, Editor, Shell, Development). `struct AvibePrefsControls` je Seite, `AvibePrefsBuildPage()`, `AvibePrefsShellSettings()`; Datei mit Praefix `shell_`; `AvibePrefsLoad/Save` nehmen jetzt Editor- und Shell-Werte; `AvibeApplyPrefs()` setzt die Shell-Werte an der Shell-Ausgabe. Nicht gebaut/getestet.

- Seite "Allgemein" im Einstellungsfenster: Sitzung merken, Fenster merken, Seite unten, Anzeige beim Start, Zeilenende neuer Dokumente, Sicherungskopie `.bak`, Leerzeichen am Zeilenende entfernen / Datei mit Zeilenumbruch abschliessen, Startordner der Dateidialoge, Beenden ohne Nachfrage, automatisches Sichern mit Wiederherstellung (`avibe_autosave.c/.h`, Takt ueber `timer.device`). Neue Dateifunktionen `AvibeFileExists/Backup/RestoreBackup/MakeDir/Delete`. Sprachauswahl (Deutsch/Englisch) bewusst ausgelassen. Nicht gebaut/getestet.

## 2026-10-20 – Syntax-Highlighting: Tokenizer

- Branch `syntax-highlighting`. Der Tokenizer (`library/src/avibe_highlight.c`, 1631 Zeilen, C/Shell/ARexx/Make/Assembler/Lua) wurde auf dem Linux-Rechner uebersetzt (`-Wall -Wextra` ohne Warnung), an Beispieldateien geprueft und mit einem Zufallstest (200000 Zeilen je Sprache, ASan/UBSan) auf Abstuerze und ungueltige Bereiche untersucht: ohne Befund.
- Tests unter `tests/` (wie der Regex-Test); `tests/stub/exec/types.h` um `CONST_STRPTR`, `STRPTR`, `UWORD`, `NULL` erweitert.
- Entscheidungen: Farben sofort einstellbar (eigene Seite "Syntax"), die App setzt die Farben selbst. Offen: Aufbau der Bibliothek (die getesteten Dateien aus `version-api-test/` liegen nicht im Repository).

- Editor: `MUIA_AvibeEditor_SyntaxHook`, `MUIA_AvibeEditor_SyntaxColors` und `MUIM_AvibeEditor_Colorize` (neue Datei `Syntax.c`): Farben als reine Anzeigeschicht, ohne Undo und ohne "geaendert". MCC baut (Rueckmeldung des Nutzers), Farben noch nicht getestet.
- Bibliothek: `library/Makefile`, `avibe_files/` aufgeloest nach `library/src/`, echtes `Obtain`/`Release`, drei neue Highlight-Funktionen, Testprogramm `library/test/avibe_library_test.c`. Nicht gebaut/getestet (die Testversion vom 12.10. lag nur als Binaerdateien in `library/build-version-api/`).
- Bibliothek: `init.c` definierte eine eigene `struct Library` (Konflikt mit der des SDK, Build-Fehler beim ersten Versuch); umbenannt in `struct AvibeLibBase`, `DeleteLibrary(&libBase->libNode)`. Nicht erneut gebaut.

## 2026-10-21 – Syntax-Hervorhebung in der App

- Rueckmeldung des Nutzers: `avibe.library` 1.1 baut und der Test auf dem Pegasos2 lief (Version, Spracherkennung, Tokenliste, Kommentar ueber das Zeilenende).
- App: neues Modul `avibe_syntax.c/.h` (Bibliothek oeffnen, Hook je Dokument, Nachfaerben mit 300 ms Pause), Felder `language`, `syntaxHook`, `syntaxDirty` in `AvibeDocument`, Aufrufe in `main.c` (Init, Poll, Wait-Maske, Free, `ApplyAll` bei "Anwenden"), `AvibeDocumentSetPath` richtet die Sprache ein. Seite "Syntax" im Einstellungsfenster. Bibliotheks-Header `avibe_version.h` -> `avibe_lib_version.h` (Namenskollision mit `inc/avibe_version.h`).
- Nicht gebaut/getestet.

- Rueckmeldung: `.c` wird gefaerbt, `.txt` bleibt ungefaerbt, die automatische Erkennung funktioniert.
- AmigaShell: Befehlsliste mit der AmigaDOS-Referenz (wiki.amigaos.net) abgeglichen und auf 193 Befehle erweitert; Befehle an der Befehlsstelle (`run`, Umleitungen) als Funktion. Zwei unsortierte Listen (`shDot`, `cTypes`) korrigiert, Pruefskript `tests/check_highlight_lists.py`.
- Menue Ansicht -> "Syntax-Sprache" (je Dokument waehlbar), Sprache in der Statuszeile. Nicht gebaut/getestet.

- Menue aufgeraeumt: "Suchen und Ersetzen..." nach Bearbeiten, "Naechstes/Vorheriges Dokument" nach Ansicht (zwischen "Alles ausklappen" und "Syntax-Sprache"); die Menues "Suchen" und "Dokumente" entfallen. Nur `avibe_menu.c`, nicht gebaut.

- Einstellungsfenster: Seitenliste nach Inhalt breit (kein waagerechter Rollbalken), Fenster 860 Pixel, Knopf "Schliessen", `AvibePrefsToFront()` nach Anwenden/Speichern. Nicht gebaut/getestet.

## 2026-10-21 – Version 0.3

- `inc/avibe_version.h`: 0.3, Datum 21.10.2026 (einzige Stelle fuer die Version; `$VER`, Aboutbox und `make release` folgen). `dist/LIESMICH.txt`: Titel und Abschnitt "Neu in 0.3". Die Bibliothek hat ihre eigene Version (avibe.library 1.1) und bleibt unveraendert.

## 2026-10-22 – Listen Fkt, Str und Sym

- Branch `symbol-listen`. Bibliothek 1.2 / API 1.2: `ScanSymbols` (`library/src/avibe_symbols.c`) liefert Funktionen, Zeichenketten und Symbole je Sprache. Test auf dem Linux-Rechner: `tests/symbols_test.c` (alle Sprachen und Grenzfaelle), Abgleich der Funktionslisten mit einer Mustersuche ueber mehrere Quelldateien des Projekts (gleiche Treffer), Zufallstest mit ASan/UBSan ohne Befund. Dabei gefunden und behoben: `extern "C"` lieferte "C" als Zeichenkette; Makrofunktionen wie `DISPATCHER(Name)` wurden unter dem Makronamen gelistet; Reihenfolge Symbol/Zeichenkette in einer Zeile.
- App: neues Modul `avibe_symlist.c/.h` (drei Listen im rechten Seitenbereich, Doppelklick springt, Nachfuehren mit Pause), `doc->textRevision`, `AvibeSyntaxScanSymbols()` / `AvibeSyntaxSymbolsAvailable()`, `AvibeCreateEditorLayout()` bekommt die Listen. Nicht auf dem Amiga gebaut/getestet.
- Bibliothekstest `avibe_library_test` zeigt zusaetzlich eine Symbolsuche ueber ein C-Beispiel.
- Linkfehler auf dem Zielrechner (`undefined reference to INewlib`): Der Compiler machte aus einer Nullschleife und `Copy()` in `avibe_symbols.c` Aufrufe von `memset`/`memcpy`, wodurch `libc.a` eingebunden wurde. `library/Makefile` uebersetzt jetzt mit `-fno-tree-loop-distribute-patterns`. Pruefung: `ppc-amigaos-nm -u library/obj/avibe_symbols.o` darf nur `AvibeHighlightLine` zeigen.

## 2026-10-22 – Version 0.4

- Rueckmeldung des Nutzers: Listen Fkt/Str/Sym laufen auf dem Pegasos2, Branch `symbol-listen` in `main` gemerged. Programmversion auf 0.4 (`inc/avibe_version.h`, 22.10.2026), `dist/LIESMICH.txt` ("Neu in 0.4", Hinweis, die alte avibe.library zu ersetzen). avibe.library bleibt 1.2.

## 2026-10-26 – Projektbaum

- Branch `projektbaum`. Entscheidung des Nutzers: Ordner auf der Platte als Projekt, zusaetzlich eine kleine Projektdatei im Ordner; der Ordner wird ueber das Menue und ueber die Seite "Development" gesetzt.
- Neu: `avibe_project.c/.h` (Baum), `avibe_projectfile.c/.h` (reine Hilfsfunktionen, getestet mit `tests/projectfile_test.c`), Seite "Development", drei Menuepunkte unter Projekt, `projectdir` in den Einstellungen, Layout liefert den Baum (`AvibeCreateEditorLayout` bekommt `project`). Nicht auf dem Amiga gebaut; die NListtree-Aufrufe konnten hier nicht geprueft werden (kein Header).
- Rueckmeldung: `make dev` stoppte in `avibe_project.c`: `MUIV_NListtree_Insert_PrevNode_Tail` braucht `IPTR`, das dieses SDK nicht kennt; ersetzt durch den Wert `(ULONG)-1`.
- Rueckmeldung: das Programm friert beim Oeffnen eines Projektordners ein (Ursache noch offen). Protokollzeilen im DEV-Log (`PROJEKT: ...`) zeigen jetzt, wie weit das Einlesen kommt; je Ordner werden hoechstens 2000 Eintraege gelesen. Gefunden dabei: die Doppelklick-Benachrichtigung war falsch eingerichtet (Modus `MUIV_NListtree_DoubleClick_All` gehoert in die Objekterzeugung, die Benachrichtigung lauscht auf `MUIV_EveryTime`); korrigiert.
- Log des Nutzers: Das Einlesen kommt bis "Eintraege gelesen (8)" und haengt dann (Sortieren oder Einfuegen in den Baum). Weitere Protokollzeilen vor und nach jedem Einfuegen eingebaut.
- 26.10.2026: Haenger beim ersten Kindknoten-Insert; Versuch ohne MUIA_NList_Quiet beim Aufbau.
- 26.10.2026: Haenger weiter beim ersten Ordner-Kind; EmptyNodes auf TRUE (leere Ordner bleiben sichtbar).
- 26.10.2026: Haenger beim ersten Kind-Insert bleibt (auch mit EmptyNodes TRUE). Diagnosemodus: Variable AVIBE_TREEMODE (0..4) schaltet Insert-Varianten um; jeder Insert wird mit allen Parametern protokolliert.
- 26.10.2026: Rechner hing komplett. Verdacht: String-Konstruktor liest den User-Wert (1) als Zeiger; tn_User wird jetzt nach dem Insert gesetzt, Insert selbst bekommt user=0.
- 26.10.2026: Projektbaum laeuft. Ordner im Baum farbig (blau) und fett per NList-Escape (AVIBE_FOLDER_STYLE).
- 26.10.2026: Haenger beim Beenden: tn_User wird vom String-Destruktor als Zeiger freigegeben. Knoten werden jetzt in project->nodes gemerkt, tn_User bleibt 0.
- 26.10.2026: Projektbaum in main (v0.4 + Baum). Diagnosemodus AVIBE_TREEMODE und Insert-Protokoll wieder entfernt.
- 26.10.2026: Projektassistent (Branch projektassistent): Menue "Neues Projekt...", Fenster Name/Ordner/Vorlage, Vorlagen leer/shell/mui/lib, erzeugtes Makefile (src/*.c, Kennzeile AUTOMATISCH ERZEUGT, Makefile.user), neue Projektdatei-Schluessel type/target/cflags/ldflags. Generator getestet (tests/projectgen_test.c, Shell- und Lib-Vorlage und erzeugtes Makefile unter Linux uebersetzt); MUI-Vorlage und Dialog nur ungeprueft (kein SDK hier).
- 27.10.2026: MAKE_ID fehlt im SDK; Fenster-IDs jetzt als Hex-Werte (Assistent und MUI-Vorlage).
- 27.10.2026: MUI-Vorlage: Makefile bekommt -lauto (Linkfehler IMUIMaster/IIntuition), Vorzeichen-Warnung in der Hauptschleife behoben.
- 27.10.2026: MUI-Vorlage oeffnet muimaster.library selbst (MUIMasterBase/IMUIMaster), -lauto oeffnet sie nicht.
- 27.10.2026: Eingebaute Shell fand make nicht (Suchpfad wird nicht geerbt). Neu: Einstellung 'Zusaetzliche Pfade' (Development, shellpath); Befehl laeuft ueber Skript T:AvibeShell_... mit Path ... ADD QUIET.
- 27.10.2026: DeleteFile -> Delete (OS4-Name) in avibe_shell.c.
- 27.10.2026: Build (Branch build): Reiter Build, Menue Bauen/Aufraeumen/Abbrechen (B), Runner (async make), Fehlerzeilen-Parser mit Doppelklick-Sprung. Ungeprueft auf dem Amiga.
- 27.10.2026: avibe_runner.c: fehlendes #define __USE_INLINE__ ergaenzt (Linkfehler Open/Close/...).
- 27.10.2026: Makefile clean: Delete statt rm (Amiga hat kein rm); RM/RMFLAGS in Makefile.user ueberschreibbar.
- 27.10.2026: Fehler/Warnungen des Builds stehen im Reiter Debugging Infos (Datei, Zeile, Spalte; Doppelklick springt); Reiter wird nach einem Lauf mit Meldungen gewaehlt. Parser liefert den Meldungstext.
- 27.10.2026: Zusammenfassung des Builds nur noch im Reiter Debugging Infos (mit Zahl der Ausgabezeilen, zur Diagnose fehlender Compilermeldungen); Reiter Build hat nur Knoepfe und Liste.
- 27.10.2026: Compilermeldungen (stderr) kamen nicht an: SystemTags bekommt NP_Error = Pipe, NP_CloseError FALSE (Runner und Terminal-Shell).
- 27.10.2026: SystemTags: SYS_Error/SYS_CloseError statt NP_Error (SDK dostags.h; NP_Error wirkte nicht).
- 27.10.2026: Build-Farben dunkler (lesbar auf hellgrauem Listenhintergrund): Fehler B00000, Warnung 8A4B00, Hinweis 1C4A9E.
- 28.10.2026: Debugging-Infos-Liste blieb leer bis zum Klick (Einfuegen im verdeckten Reiter): nach dem Umschalten MUIM_NList_Redraw und Sprung zum ersten Eintrag.
- 28.10.2026: Meldungsliste in Debugging Infos blieb unsichtbar: Zeilen werden erst nach dem Umschalten des Reiters eingefuegt (NList berechnet Spaltenbreite beim Einfuegen, im verdeckten Reiter 0).
- 28.10.2026: Debugging-Infos-Liste: Zeilen werden per MUIM_Application_PushMethod eingefuegt (erst nach dem Layout des umgeschalteten Reiters, vorher war der Text bis zum Klick unsichtbar).
- 28.10.2026: Fehlerfarbe 900000 statt B00000 (NList liest die Stiftangabe offenbar nur sicher, wenn sie mit einer Ziffer beginnt).
- 28.10.2026: Projektbaum blendet auch *.o und *.d aus (wie *.info); Test erweitert.
- 28.10.2026: Projektbaum: Eintraege werden hinter dem vorigen Geschwister eingefuegt statt per PrevNode_Tail (Versuch gegen falsche Einrueckung von 'src' nach leerem Ordner 'inc').
- 28.10.2026: Projektbaum: leere Ordner werden als Blatt (ohne TNF_LIST) eingefuegt, weil NListtree den Eintrag nach einem leeren Listenknoten eingerueckt zeichnete (Log bestaetigte: Baumstruktur war richtig). Diagnose-Log der Eltern-Knoten bleibt im Dev-Build.
- 28.10.2026: Version 0.5: avibe_version.h (0.5, 28.10.2026), LIESMICH.txt und README.md angepasst.
- 28.10.2026: Starten: Menue Projekt > Starten (R) und Knopf im Reiter Build fuehren das gebaute Programm ueber den Runner aus (Ausgabe im Reiter Build, Stopp = Ctrl-C). AvibeGenProgramPath (getestet), AvibeProjectFileExists. Terminal-Reiter nutzt den Runner bereits (AvibeRunnerStart in avibe_shell.c) und bleibt wegen Eingabezeile und Verlauf.
- 28.10.2026: main.c: Puffer der Meldung 'Programm gibt es noch nicht' vergroessert (Warnung -Wformat-truncation).
- 28.10.2026: Stufe 3: Compiler/SDK-Konfiguration. Neu: avibe_toolchain.c/.h (Aufloesen global+Projekt, SDK-Erkennung mit Suchlisten, reine Funktionen, tests/toolchain_test.c), Projektschluessel compiler=/stdflags=, Prefs compiler/stdflags/sdkinclude/sdklib mit Gruppe 'Compiler und SDK' und Knopf 'SDK erkennen' (ID 326), Makefile-Generator nimmt die Konfiguration (CC, CFLAGS, -I/-L).
- 28.10.2026: AVIBE_TC_DIRLEN auf 320 (wie AVIBE_PREFS_DIRLEN), Report-Puffer 1100: lange SDK-Pfade werden nicht mehr abgeschnitten (Formatwarnung).
- 28.10.2026: Version 0.6: avibe_version.h (0.6), LIESMICH.txt (Abschnitt 'Neu in 0.6': Starten, Compiler und SDK), README.md angepasst.
- 28.10.2026: Vorlage 'AmigaOS-Bibliothek (.library)' (Typ amilib, 5 Dateien, Muster avibe.library; Makefile mit -nostartfiles und -fno-tree-loop-distribute-patterns, kein Starten) und Felder Compiler/Optionen pro Projekt auf der Seite Development (AvibeProjectSetInfo/AvibePrefsSetProjectInfo/AvibePrefsDevelopmentInfo nehmen jetzt AvibeProjectInfo).
- 29.10.2026: Build schreibt die komplette Ausgabe nach build.log im Projektordner (OpenBuildLog/WriteBuildLog/CloseBuildLog in avibe_build.c).
- 29.10.2026: Bibliotheksvorlage: Beispielaufruf im Kopf von <ziel>_lib.h korrigiert (iface->Add(2, 3) ohne Self; der OS4-Compiler setzt Self selbst ein); Test prueft das.
- 29.10.2026: README: veralteten Abschnitt 'Noch offen' durch eine Roadmap ersetzt (erledigt, offen laut festlegeung_Avibe.txt, Ideen).
- 30.10.2026: Suche im Projekt: Bereich 'Projektordner' im Such-Fenster und Menue Bearbeiten > 'Im Projekt suchen...' (54); ueberspringt *.info/*.o/*.d/*.bak/build.log, relative Pfade in der Trefferliste. Neue reine Helfer in avibe_projectfile.c (SkipSearchName, ValidName, IsInside, ParentPath, BaseName), getestet.
- 30.10.2026: Dateioperationen im Projektbaum: neues Modul avibe_treeops.c/.h; Menue Projekt: Neue Datei, Neuer Ordner, Umbenennen, Loeschen (55-58); AvibeFileRename, AvibeProjectActiveEntry. Ungeprueft auf dem Amiga.
- 30.10.2026: Ordner importieren (Menue Projekt, 59): avibe_import.c/.h, Typ import, rekursives Makefile (AvibeGenMakefileEx, AvibeProjectScanImport), fremdes Makefile -> Makefile.old, Avibe-Import.log im Ordner. Ungeprueft auf dem Amiga.
- 30.10.2026: Import: exclude= in Avibe.project (AvibeProjectIsExcluded), Kandidaten tests/test/example(s)/stub(s)/build/doc(s) werden vorgeschlagen und eingetragen, Warnung bei mehreren main( (AvibeProjectHasMain); Ergebnis des ersten Tests: Avibe Coder selbst importiert, baut wegen mehrerer Programme im Ordner nicht ohne exclude.
- 31.10.2026: avibe_check.c: AvibeLog() nur noch im DEV-Build (ohne -DAVIBE_DEV fehlte das Symbol beim Linken; fiel beim Bauen des importierten Projekts ueber den erzeugten Makefile auf). Import: Test mit Avibe Coder selbst: Bauen laeuft bis zum Linken durch (exclude=tests,library,editor_mcc,build).
- 31.10.2026: Import: include= in Avibe.project (zusaetzliche -I-Ordner trotz exclude, AvibeProjectSplitList), Test mit Avibe Coder selbst.
- 31.10.2026: Version 0.7: avibe_version.h (0.7, 31.10.2026), LIESMICH.txt (Abschnitt 'Neu in 0.7': Import, Projektsuche, Dateioperationen, amilib-Vorlage), README.md angepasst.
- 31.10.2026: Version 0.8 (in Arbeit), Schoenheitsfehler: Editor bekommt eine waagerechte Scrollleiste (MUIA_TextEditor_HorizontalSlider) fuer Zeilen, die breiter sind als das Fenster (z. B. lange SRC-Zeilen im Makefile). Ungeprueft auf dem Amiga.
- 31.10.2026: Version 0.8: Statuszeile mit Lamp.mcc (optional; ohne Klasse bleibt 'Bereit' im Text; avibe_lamp.h, AvibeUiCreateStatusLamp). Projektbaum: Kontextmenue per Rechtsklick (Neue Datei, Neuer Ordner, Umbenennen, Loeschen, Aktualisieren, Im Projekt suchen) ueber MUIA_ContextMenu. Linienstil des Baums: NListtree hat dafuer kein Attribut, nur die MUI-Einstellung. Ungeprueft auf dem Amiga.
- 31.10.2026: Statuslampe: Lamp.mcc ohne MUI_GetClass/MUI_FreeClass (veraltet) angelegt; fehlt die Klasse, liefert MUI_NewObject NULL.
- 31.10.2026: Editor: waagerechte Leiste war senkrecht (Scrollbar.mui braucht MUIA_Group_Horiz) und presste den Editor auf ~75 Pixel Breite; MUIA_Group_Horiz ergaenzt.
- 31.10.2026: Statuslampe wird rot, solange Bauen/Aufraeumen, ein gestartetes Programm oder ein Shell-Befehl laeuft (AvibeUiSetStatusBusy), sonst gruen.
- 31.10.2026: Version 0.8: avibe_version.h (0.8), LIESMICH.txt (Abschnitt 'Neu in 0.8'), README.md angepasst. Der Tag v0.8 stand zuerst auf einem Stand mit Version 0.7 und wurde danach auf diesen Commit gesetzt.
- 31.10.2026: Mehrsprachigkeit (Branch mehrsprachig): AmigaOS-Kataloge, Englisch eingebaut, Deutsch als Katalog. 385 Texte in catalogs/avibe.cd und deutsch.ct; MSG() aus avibe_locale.h; Werkzeuge tools/catalog.py (erzeugt avibe_msg.h/.c und die .catalog-Dateien ohne FlexCat), tools/i18n.py (einmaliger Umbau der Quelltexte), tests/catalog_check.py. Statische Textfelder (Tabs, Cycle-Eintraege, Pruefung der MUI-Klassen, Assistent) werden zur Laufzeit gefuellt. Tests fuer Regex/Toolchain erwarten jetzt die englischen Texte (Host-Stub tests/stub/locale_stub.c). Ungeprueft auf dem Amiga.
- 31.10.2026: Katalog heisst nach dem Systemnamen der Sprache: catalogs/german.ct, dist/Catalogs/german/ (Alias deutsch ebenfalls erzeugt). Die Locale-Einstellung meldet "german"; "deutsch" wurde nicht gefunden.
- 31.10.2026: Katalog: LANG-Chunk muss der Sprachname "deutsch" sein, auch wenn der Ordner (Systemname) "german" heisst (verglichen mit diskimagegui.catalog). catalogs/deutsch.ct mit "## language deutsch" und "## dir german".
- 31.10.2026: Katalog-Fehler gefunden (Vergleich mit diskimagegui.catalog): IFF-Chunks FVER/LANG werden auf gerade Laenge aufgefuellt, nicht auf 4; STRS-Eintraege dagegen auf 4. Vorher lehnte locale.library den Katalog ab. tests/catalog_check.py prueft jetzt den Chunk-Aufbau.
- 31.10.2026: Version 0.9: avibe_version.h (0.9), README.md angepasst. Mehrsprachigkeit auf dem Amiga getestet (deutscher Katalog wird geladen, Oberflaeche passt).
- 01.11.2026: Weg zu 1.0 (Branch v1-0-oberflaeche), Schritt 1-3: Hauptfenster fuellt den ganzen Bildschirm (MUIV_Window_Width/Height_Screen(100), danach AvibeFitWindowToScreen per ChangeWindowBox; gemerkte Groesse wird nur zurechtgerueckt). Rahmentitel Projekt/Editor/Ausgabe/Informationen entfernt. Verschiebbare Teiler (BalanceObject) zwischen Projektbaum | Editor | Informationen und Editor | Ausgabe. Ungeprueft auf dem Amiga.
- 01.11.2026: Schritt 4: Werkzeugleiste mit TheBar.mcc/TheBarVirt.mcc (avibe_toolbar.c/.h, eigene 24x24-Symbole aus tools/icons.py, eingebaut als ARGB-Brushes). Schaltflaechen melden die Menue-IDs. TheBar.mcc und TheBarVirt.mcc in der Klassenpruefung (Text "Paket MCC_TheBar installieren", Katalog 385 Texte). Ungeprueft auf dem Amiga.
- 01.11.2026: Toolbar-Symbole: eingebaute ARGB-Brushes zeigten auf dem Amiga zerlegte Zeilen; Wechsel auf PNG-Streifen dist/Pics/avibe.png (PROGDIR:Pics, MUIA_TheBar_Strip). src/avibe_toolbar_icons.c entfaellt.
- 01.11.2026: Toolbar-Bilder im Programm: PNG-Streifen als Datenfeld (avibe_toolbar_png.c), beim Start nach T:avibe_toolbar.png geschrieben, beim Beenden geloescht; PROGDIR:Pics/avibe.png hat Vorrang. Kein Pics-Ordner mehr noetig.
- 01.11.2026: Toolbar: Tooltip (MUIA_ShortHelp) wird in AvibeToolbarConnect ausdruecklich auf jede Schaltflaeche gesetzt (MUIM_TheBar_GetObject). Erscheint nur, wenn Bubble Help in den MUI-Einstellungen eingeschaltet ist.
- 01.11.2026: Python 2.5.6: Syntax-Hervorhebung (Schluesselwoerter inkl. print/exec/with, Konstanten, eingebaute Typen/Funktionen, #-Kommentare, '''/"""'-Strings ueber mehrere Zeilen, u/r/ur-Praefixe), Symbole (def/class), Menue Ansicht -> Syntax-Sprache "Python", Endungen .py/.pyw. avibe.library muss neu gebaut werden (make -C library). Host-Tests laufen.
- 01.11.2026: Editor-Komfort (Branch v1-0-oberflaeche): Gehe zu Zeile (Strg-G, Fenster avibe_gotowin.c), F3/Umschalt-F3 und Wort suchen, Ein-/Ausruecken (Tab/Umschalt-Tab), Auskommentieren, Auto-Einruecken, Klammerrahmen und Sprung, drei Lesezeichen im Menue. Neue Datei src/avibe_editcmd.c, in editor_mcc Comfort.c plus Aenderungen in HandleInput.c, PrintLineWithStyles.c, GetSetAttrs.c; 14 neue Katalogtexte (tools/addmsg.py haengt Texte an .cd/.ct an). Host-Test tests/editcmd_test.c. Auf dem Amiga ungetestet; AvibeEditor.mcc muss neu gebaut werden.
- 01.11.2026: Zuletzt geoeffnet (Dateien/Projekte, ENVARC:AvibeCoder.recent, Test recent_test.c), Drag & Drop per AppWindow (avibe_drop.c, ReturnID 384), Projekteinstellungen-Fenster (avibe_projset.c, AvibeProjectSetFullInfo); alle neuen Menueeintraege (IDs 60..99) werden in main.c per Schleife an die Hauptschleife gemeldet. 13 neue Katalogtexte. Ungetestet auf dem Amiga.
- 02.11.2026: Nachschlagen (Definition in Projekt/SDK-Headern, AutoDoc, Vervollstaendigung: avibe_defindex.c, avibe_lookup.c, Test defindex_test.c), Debug-Hilfe (gdb im Build-Reiter, Log laden, Parser fuer "datei.c:zeile"), Werkzeugleiste ausgegraut je Zustand, Tastenkuerzel-Fenster und dist/Avibe.guide (AmigaGuide). Ctrl-Space als Tastenwunsch im Editor (AVIBE_KEYREQ_COMPLETE). Ungetestet auf dem Amiga.
- 02.11.2026: Absturz beim Start (DSI in main()+0x10, Stackframe ~74 KB bei 64 KB Stack): struct AvibeLookup enthaelt zwei AvibeDefIndex mit je 8192 Bucket-Zeigern (32 KB) und lag als lokale Variable in main(). Jetzt static. Lehre: grosse Strukturen nie auf den Stack.
- 02.11.2026: Auto-Einruecken: Zeile, die auf { endet, rueckt die naechste Zeile um einen Tab weiter ein (bisher wurde nur die Einrueckung der Vorzeile uebernommen). Comfort.c: ueberfluessigen Dateikopf entfernt. Rueckmeldung vom Test: Tab/Klammer-Eingabe frieren ein, Lesezeichen/Klammerrahmen/Hervorhebung ohne Wirkung - Ursache noch offen.
- 02.11.2026: Test auf dem Amiga (nach sauberem Neubau von AvibeEditor.mcc/avibe.library): Strg-G, F3, Tab, Klammerrahmen, Lesezeichen, Python, Hervorhebung laufen; die frueheren Freezes kamen von veralteten Objektdateien. Neu: "}" auf einer nur aus Leerraum bestehenden Zeile nimmt eine Einrueckungsebene zurueck (Key_Normal in HandleInput.c). Auskommentieren meldet noch einen Fehler (in Klaerung).
- 02.11.2026: Auskommentieren ueber das Menue tut auf dem Amiga nichts (keine Meldung). Diagnose: main.c schreibt COMMENT-Zeilen ins DEV-Log (Dokument, Sprache, Ergebnis).
- 02.11.2026: Log zeigte: Auskommentieren aendert den Text (750 -> 752 Bytes, zweiter Aufruf zurueck auf 750), nur die Anzeige wurde nicht aufgefrischt. EditLines ruft nach Quiet FALSE jetzt MUIM_TextEditor_Redraw (MADF_DRAWOBJECT).
- 02.11.2026: Ctrl-Leertaste (Vervollstaendigung) stuerzte ab: AvibeLookupComplete legte zwei AvibeDefIndex (je 32 KB) auf den 64-KB-Stack. Jetzt static (ebenso in AvibeLookupDefinition). Test 4 (Zuletzt geoeffnet, Drag&Drop, Projekteinstellungen) und Definition nachschlagen laufen. Auskommentieren: Log zeigt, dass der Text sich aendert (+2/-2 Bytes), auf dem Bildschirm sieht der Anwender nichts - in Klaerung.
- 02.11.2026: DEV-Log aufgeraeumt: Ablaufzeilen "PROJEKT:" und "BAUM:" (Baumaufbau, Knoten) entfernt; Fehlermeldungen bleiben.
- 02.11.2026: Auskommentieren/Ein-/Ausruecken ueber das Menue: Zeilenumbau war zwei Undo-Schritte (Loeschen + Einfuegen), Strg-Z entfernte die Zeile. Neue mcc-Methode MUIM_AvibeEditor_UndoGroup (Comfort.c, UserAction.chain): EditLines fasst beide Schritte zu einem zusammen; Undo/Redo laufen ueber UndoChain/RedoChain. Host-Stub tests/stub/editcmd um Redraw/UndoGroup ergaenzt (Test lief seit dem Redraw-Commit nicht mehr). AvibeEditor.mcc muss neu gebaut werden.
- 02.11.2026: Auskommentieren per Menue war sofort wieder weg, weil Menue-Ausloeser doppelt ankommen (wie bei Neu/Oeffnen/Rueckgaengig, siehe AvibeDrainAfterDialog): der zweite Auftrag nahm die Aenderung zurueck. main.c verwirft jetzt nach jedem Eintrag der Menue-IDs 60..99 den doppelten Auftrag. Test 5 (Definition, SDK-Namen, AutoDoc, Vervollstaendigung) laeuft. Hervorhebung fiel nach mcc-Neubau ohne "clean" wieder aus (veraltete Objekte, .depend wird auf dem Amiga nicht zuverlaessig erzeugt): editor_mcc/mcc/Makefile laesst jetzt alle Objekte von private.h und den mcc-Headern abhaengen.
- 02.11.2026: Abschlusstest auf dem Amiga (Pegasos2): alle Punkte der 1.0-Wunschliste laufen (Editor-Komfort, Python, Zuletzt geoeffnet, Drag&Drop, Projekteinstellungen, Nachschlagen/AutoDoc/Vervollstaendigung, gdb, Crashlog, Toolbar, Kuerzel, Hilfe). Auskommentieren nach Korrektur der doppelten Menue-Ausloeser laut Anwender in Ordnung. Noch offen: Merge nach main, Version 1.0, LIESMICH "Neu in 1.0" (auf Zuruf).
- 02.11.2026: Vor Version 1.0 aufgeraeumt: alle MUIA_/MUIM_/MUIV_/MUIP_/MUIF_TextEditor_*-Bezeichner und TextEditor_Dummy heissen jetzt ..._AvibeEditor_* / AvibeEditor_Dummy (Werte unveraendert); include/mui/TextEditor_mcc.h ist in AvibeEditor_mcc.h aufgegangen; AvibeTextEditorClass/-Dispatcher heissen AvibeEditorClass/-Dispatcher; Kommentare, Logtexte, Debug-Variable (avibeeditor.mcc.debug), README, Tests (Stub tests/stub/editcmd/mui/AvibeEditor_mcc.h) angepasst; zwei alte Sicherungsdateien src/*.vor-haschanged-* entfernt. Die Lizenzkoepfe (Copyright TextEditor.mcc Open Source Team, LGPL), COPYING, editor_mcc/AVIBE-CHANGES.md und LIB_COPYRIGHT bleiben, weil die LGPL sie verlangt. Alte Tagebucheintraege bleiben unveraendert. AvibeEditor.mcc muss mit "make clean" neu gebaut werden. Auf dem Amiga ungetestet.
- 03.11.2026: Hilfe vor 1.0: Kuerzelliste geprueft (Menue, Keybindings.c, HandleInput.c, Shell) und in MSG_SHORTCUTS_TEXT um Editor-/Shell-/Dialogtasten ergaenzt (Katalog neu erzeugt, 436 Texte). dist/Avibe.guide ersetzt durch dist/Help/deutsch|english/Avibe.guide (Kurzhilfe, alle Kuerzel) und User.guide (vollstaendiges Handbuch, 17 Kapitel). avibe_help.c waehlt per AvibeLocaleIsGerman() PROGDIR:Help/<sprache>/ mit Rueckfall auf die andere Sprache; Makefile release kopiert dist/Help. Neuer Test tests/guide_check.py. Nicht auf dem Amiga getestet.
- 03.11.2026: make dev fand mui/AvibeEditor_mcc.h nicht (frueher kam TextEditor_mcc.h aus dem installierten SDK): Makefile-CFLAGS um -Ieditor_mcc/include ergaenzt.
- 03.11.2026: editor_mcc/include enthaelt eigene Kopien von libraries/mui.h u. a., die die SDK-Header ueberdeckten (MUIA_Scrollgroup_AutoBars fehlte): Makefile nimmt den Ordner jetzt mit -idirafter (SDK zuerst), nur AvibeEditor_mcc.h kommt von dort.
- 03.11.2026: make dev baut AvibeEditor.mcc und avibe.library nicht mit; neue Ziele "make libs" (beide bauen) und "make all-dev" (libs + dev). Titelzeile von editor_mcc/mcc/Makefile auf AvibeEditor.mcc.
- 03.11.2026: make libs scheiterte an der alten, erzeugten editor_mcc/mcc/Makefile.dep (Verweis auf TextEditor_mcc.h). "make clean" im mcc loescht Makefile.dep jetzt mit.
- 03.11.2026: Hilfe fand die Guides nicht: PROGDIR:Help/<sprache>/ gab es neben dem DEV-Programm nicht (liegt in dist/Help). "make dev" kopiert dist/Help jetzt nach ./Help.
- 03.11.2026: Hilfe: Multiview wird asynchron gestartet, PROGDIR: galt dort fuer dessen eigenen Ordner => Guide nicht gefunden. AvibeHelpOpenGuide loest den Pfad jetzt per Lock/NameFromLock in einen vollstaendigen Namen auf.
- 03.11.2026: Hilfe (AmigaGuide) wurde zweimal geoeffnet: Menue-Ausloeser kam doppelt an, AVIBE_MENU_HELP_GUIDE (18) lag ausserhalb des Verwerfens fuer IDs 60..99. Jetzt ebenfalls per AvibeDrainAfterDialog behandelt.
- 03.11.2026: Highlighting erweitert: neue Sprachen AmigaGuide (AVIBE_LANG_GUIDE) und HTML/XML (AVIBE_LANG_HTML, Zustaende Kommentar/Tag ueber Zeilen) in avibe_highlight.c, Menue Ansicht > Syntax-Sprache auf elf Eintraege (Exclude-Masken neu), Kommentar fuer Guide "@rem"; C: AmigaOS-Typen (Node, Window, Hook ...), *IFace-Typen, Tag-/Flaggennamen (MUIA_Window_Title, WA_Title) als Konstanten, MUI-Baumakros (VGroup, Child, End ...). Neuer Test tests/langs_test.c; Fuzz-Test, Listenpruefung, Symbol- und editcmd-Test bestanden. Neu bauen: avibe.library und Programm. Nicht auf dem Amiga getestet.
- 03.11.2026: Version 1.0 gesetzt: AVIBE_VERSION 1.0 (03.11.2026), avibe.library 1.0 (03.11.2026, Revision von 2 auf 0, API-Version bleibt 1.2), AvibeEditor.mcc Datum 03.11.2026, LIESMICH-Titel "Avibe Coder 1.0" (Abschnitt "Neu in" unveraendert). Kein Merge, kein Tag.
- 03.11.2026: dist/LIESMICH.txt: Abschnitt "Neu in 1.0" geschrieben (mit Zustimmung), Hinweistext statt "fruehe Testversion", Voraussetzungen (TheBar, avibe.library 1.0) und Installation (Catalogs, Pics, Help) angepasst.
- 03.11.2026: LIESMICH: Seite Development nicht mehr "leer", Platzhalter "Debugging Infos" aus den Grenzen entfernt, Funktionsliste um Editor-Komfort und Nachschlagen ergaenzt.
- 03.11.2026: LIESMICH: Kontaktadresse eingetragen (Lizenz-Platzhalter bleibt offen).
- 03.11.2026: Lizenz: Avibe Coder selbst "Alle Rechte vorbehalten" (LIESMICH, User.guide de/en, Kopfzeilen in avibe_locale.[ch], avibe_toolbar.[ch]); AvibeEditor.mcc bleibt unter LGPL 2.1 (COPYING, Lizenzkoepfe unveraendert).
- 03.11.2026: make prod baut jetzt eine komplette Auslieferung (libs, Programm ohne Log, LIESMICH, COPYING, Catalogs, Help, mcc, library, Archiv) nach build/Avibe_Coder_<Version>/. Pics entfaellt in prod und release (Symbole sind im Programm eingebettet); LIESMICH angepasst.
- 03.11.2026: tools/__pycache__/*.pyc waren versehentlich eingecheckt (blockierte git checkout auf dem Amiga-Rechner): aus dem Index entfernt, __pycache__/ und *.pyc in .gitignore.
- 03.11.2026: LIESMICH (Neu in 0.9): praezisierter Verweis auf README/GitHub aus dem alten lokalen Commit 5f68a35 uebernommen.
- 03.11.2026: editor_mcc/README.md angelegt: Herkunft (TextEditor.mcc 15.56, LGPL 2.1), Tabelle und Liste der Unterschiede zu TextEditor.mcc, Bauen, Stand; AVIBE-CHANGES.md: "nicht gebaut/getestet"-Hinweise aktualisiert.
- 03.11.2026: README.md neu als Kurzbeschreibung (Funktionen, Highlight-Sprachen, Voraussetzungen, Installation, Hilfe, Lizenz; ohne Bauanleitung). Die bisherige ausfuehrliche README steht unveraendert als ENTWICKLUNG.md; Verweise in LIESMICH und library/Makefile angepasst.
- 03.11.2026: AvibeLanguage english blieb deutsch auf deutschem System: der zweite OpenCatalog-Versuch mit der Systemsprache lief auch bei erzwungener Sprache. Jetzt nur noch ohne AvibeLanguage.
- 03.11.2026: README.en.md (englische Fassung der Kurz-README), beide Dateien verlinken sich am Anfang.
- 03.12.2026: Verlauf Zurueck/Vorwaerts nach Spruengen: neue Logik avibe_navhist.[ch] (bis 50 Stellen, Vorwaerts-Verlauf wird bei neuem Sprung geleert, Hosttest tests/navhist_test.c) und Glue avibe_nav.[ch] (oeffnet Datei, entfaltet, setzt Cursor). Menue Bearbeiten: Amiga-U Zurueck, Amiga-I Vorwaerts (Alt-Links/Rechts ist im Editor bereits Wortsprung). Merken vor Nachschlagen, Gehe zu Zeile, Fundstellen, Fehlerliste, Fkt/Sym-Liste und Lesezeichen. Neue Texte MSG_NAV_BACK_MENU/MSG_NAV_FORWARD_MENU (438), Kuerzeltext und alle vier Guides, READMEs angepasst. Nicht auf dem Amiga getestet.
- 03.12.2026: avibe_nav.c: fehlendes #define __USE_INLINE__ und Intuition-Header ergaenzt (Build-Fehler DoMethod/GetAttr/SetAttrs auf dem Amiga).
- 04.12.2026: Highlighting fuer Hollywood (.hws, AVIBE_LANG_HOLLYWOOD): LineHollywood in avibe_highlight.c (nicht case-sensitiv, 40 Schluesselwoerter, 3 Konstanten, 1041 Befehle aus dem Hollywood-Handbuch 11.0, @-Anweisungen, #Konstanten, $FF/0x-Zahlen, ; und /* */, [[...]] und "..." ueber Zeilen), Menue Ansicht > Syntax-Sprache auf zwoelf Eintraege (Exclude-Masken neu), Kommentar-Umschaltung mit ";". Tests in tests/langs_test.c, Listenpruefung, ASan-Fuzz. Guides, READMEs, LIESMICH, ENTWICKLUNG angepasst. avibe.library und Programm neu bauen. Nicht auf dem Amiga getestet.
