<!-- Technische Dokumentation (frueher README.md). Die Kurzbeschreibung steht in README.md. -->
# Avibe Coder

## Projektstatus

Der erste MUI-Grundtest wurde auf einem realen Pegasos2 mit
AmigaOS 4.1 erfolgreich ausgefuehrt.

- Fenster mit Titel "Avibe Coder" wird angezeigt.
- Begruessungstext wird angezeigt.
- OK-Schaltflaeche beendet die Anwendung.
- Kein Fehler und kein Absturz beim Test.

## Projektregeln

- C-Quelldateien liegen in `src/`.
- Eigene Header liegen in `inc/`.
- Eigene Funktionen werden in `avibe.library` implementiert.
- `make dev` erstellt eine zeitgestempelte Testversion.
- `make prod` erstellt die Produktionsversion in `build/`.
- `make release` erstellt die Testversion fuer andere Anwender in `release/Avibe_Coder_<Version>/` (DEV-Build mit Log `PROGDIR:Avibe_Coder.log`, `AvibeEditor.mcc` aus `editor_mcc/mcc/bin_os4/`, `LIESMICH.txt` aus `dist/`, `COPYING`) und packt sie als `.lha` (nur mit dem echten `lha`; das Debian-Paket `lhasa` kann nicht packen) oder ersatzweise als `.zip`. Vorher die MCC bauen: `cd editor_mcc/mcc && make OS=os4`.
- Builds werden in `build.log` protokolliert.
- Nach erfolgreichem Test werden Funktionen hier dokumentiert.

## Hauptfenster

- Die konfigurierte Startgroesse betraegt 1100 x 700 Pixel.
- Das Hauptfenster hat keine MUI-Fenster-ID. Damit kann keine gespeicherte
  Fenstergeometrie die konfigurierte Startgroesse ueberschreiben.
- Die horizontale Hauptgruppe verteilt ihre Hoehe auf die drei Spalten.
  Gewichtete Rectangle-Fuellobjekte machen die Seitenleisten und Registerseiten
  vertikal dehnbar, obwohl deren Textobjekte selbst nur ihre Texthoehe
  benoetigen.
- Die Hauptaufteilung erhaelt das vertikale Restgewicht; die Statuszeile
  bleibt auf ihrer Mindesthoehe.
- DEV-Builds protokollieren Bildschirm-, Fenster-Aussen- und MUI-Innenmass
  nach dem Oeffnen.

## Editor: Datei oeffnen und speichern

- Die Menuepunkte `Neu`, `Oeffnen...`, `Speichern` und `Beenden` sind mit der
  Ereignisschleife verbunden.
- Das Menue `Bearbeiten` verwendet die Bearbeitungsfunktionen des aktiven
  Editors: Rueckgaengig, Wiederholen, Ausschneiden, Kopieren, Einfuegen und
  Alles markieren.
- Bearbeitungsmenueaktionen werden direkt per MUI-Benachrichtigung an den
  Editor geleitet, nicht als Anwendungs-Rueckgabewert verarbeitet.
- Der Nutzer hat bestaetigt, dass Einfuegen ueber `Bearbeiten` nun wie im
  MUI-Editor-Popup funktioniert und den Inhalt nicht mehr doppelt einfuegt.
- `Oeffnen...` und das erste `Speichern` verwenden den MUI/ASL-Dateiauswahldialog.
  Das Hauptfenster wird waehrend der Auswahl mit gepaarten `Sleep`-/`Wake`-
  Aufrufen geschlafen gelegt; es wird kein verschachtelter MUI-Ereignisloop
  gestartet. Nach dem ersten Speichern merkt sich die Anwendung den Dokumentpfad.
- Die vorherige `Filepanel.mui`-Auswahl lieferte trotz sichtbarem Dateinamen
  leere `File`- und `Drawer`-Attribute und konnte beim Abbrechen das System
  blockieren. Bis zur Klaerung dieser OS4-Laufzeitsemantik wird deshalb der
  MUI/ASL-Dateiauswahldialog verwendet.
- DEV-Logs protokollieren das Oeffnen, Bestaetigen oder Abbrechen des Dialogs,
  den ausgewaehlten Pfad, das Freigeben des Requesters und die Schritte bis zur
  Editoraktualisierung sowie Lese-/Schreibergebnis und gelesene Dateigroesse.
- Ein leerer initialer Drawer ist jetzt `NULL`; freigegeben wird nur ein Drawer,
  der tatsaechlich dynamisch alloziert wurde. So wird kein Stringliteral an
  `FreeVec()` uebergeben.
- Textdateien werden mit AmigaDOS gelesen und geschrieben. DOS-Fehler werden
  in einem MUI-Dialog angezeigt; Dateien mit eingebetteten Nullbytes werden
  als ungueltige Textdateien abgewiesen.
- Die dynamischen Dateipuffer verwenden `AllocVecTags` mit `MEMF_PRIVATE`;
  `MEMF_ANY` ist fuer das `AVT_Type`-Tag ungueltig.
- Der Nutzer hat das Laden und Anzeigen einer 6.000.000 Byte grossen
  Textdatei auf dem Zielsystem erfolgreich bestaetigt.
- Vor `Neu`, `Oeffnen...`, `Beenden` und dem Schliessen des Fensters fragt die
  Anwendung bei ungespeicherten Aenderungen nach `Speichern`, `Verwerfen` oder
  `Abbrechen`.
- DEV- und PROD-Builds liefen fuer die Dateifunktionen erfolgreich. Der Nutzer
  hat das Laden und Anzeigen einer 6.000.000 Byte grossen Datei bestaetigt.

## Editor: Einbindung der Editor-Klasse

- Der bisherige `TextinputscrollObject` wurde durch die MUI-Custom-Class
  `AvibeEditor.mcc` ersetzt.
- Die Klasse wird beim Start geladen und der Anwendung ueber
  `MUIA_Application_UsedClasses` bekannt gemacht. Kann sie nicht geladen
  werden, zeigt die Anwendung einen Fehlerdialog und startet nicht ohne Editor.
- Der Editor verwendet Festbreitenschrift und No-Wrap. Eine vertikale
  Scrollleiste ist wie im Demo der Klasse direkt neben dem MCC angeordnet.
  Der zusaetzliche Wrapper und der horizontale Slider wurden entfernt, um die
  Breitenberechnung nicht durch eine weitere Gruppe zu beeinflussen.
- Die drei direkten Spaltenkinder der Haupt-HGroup verwenden
  `MUIA_Weight` 15:70:15; die Mitte umfasst Editor und Scrollleiste. Der Nutzer
  hat auf dem Pegasos2 bestaetigt, dass danach alle Bereiche sichtbar sind und
  die Proportion stimmt.
- Editor und Ausgabebereich innerhalb der Mittelspalte erhalten beide die
  volle horizontale Breite; nur ihre vertikale Aufteilung betraegt 75:25.
- Die rechte Bereichsauswahl bleibt eine MUI-Registergruppe mit kurzen
  Reiternamen. Die vertikale Dehnung ist von der horizontalen Aufteilung
  unabhaengig eingestellt.
- Explizite `MUIA_MinWidth`-Vorgaben wurden entfernt: der Pegasos2-Test damit
  zeigte nur noch die linke Projektspalte, die uebrigen Bereiche waren nicht
  mehr sichtbar.
- Laden setzt `MUIA_AvibeEditor_Contents`; Speichern exportiert den Text mit
  `MUIM_AvibeEditor_ExportText` und gibt den Exportpuffer nach dem Schreiben
  wieder frei.
- Rueckgaengig, Wiederholen, Ausschneiden, Kopieren und Einfuegen verwenden
  die MCC-ARexx-Befehle; Alles markieren verwendet
  `MUIM_AvibeEditor_MarkText`.
- Unter `Einstellungen > Editor > Zeilennummern` laesst sich ein eigener,
  schreibgeschuetzter Editor als Nummernstreifen ein- und ausblenden.
- Aenderungen markieren die Gesamtzeilenzahl nur als veraltet. Ist der
  Nummernstreifen ausgeblendet, wird deshalb kein kompletter Dokumentexport
  zur Zeilenzaehlung ausgefuehrt. Beim erneuten Anzeigen oder Aktualisieren
  des Nummernstreifens wird die Zeilenzahl bei Bedarf einmal neu bestimmt.
  Die Inhaltsaenderungs-Benachrichtigung verwendet `MUIV_EveryTime`, damit
  auch aufeinanderfolgende Eingaben die veraltete Zeilenzahl erneut markieren.
- Bei sichtbarem Nummernstreifen wird die vollstaendige Zeilenzaehlung um
  250 Millisekunden nach der letzten Eingabe verschoben. Jede neue Eingabe
  startet diese Wartezeit erneut; so erfolgt beim fortlaufenden Tippen kein
  kompletter Dokumentexport pro Zeichen.
  Der Streifen enthaelt nur Nummern fuer die gerade sichtbaren Editorzeilen,
  nicht fuer das ganze Dokument. So waechst der Aufwand nicht mit der
  Dokumentlaenge; Scrollen aktualisiert die sichtbare Auswahl.
- AvibeEditor.mcc stellt Zeilenpositionen und Scroll-Prop-Werte bereit, zeichnet
  aber keine automatische Zeilennummernleiste. `MUIA_AvibeEditor_Prop_First`
  ist ein Pixeloffset; fuer die erste sichtbare Zeile muss er durch
  `MUIA_AvibeEditor_Prop_DeltaFactor` (Zeilenhoehe) geteilt werden.
- Die Zeilenzahl wird beim Laden direkt aus dem bereits vorhandenen Textpuffer
  ermittelt; nach Bearbeitungen wird sie aus dem Editorinhalt aktualisiert.
  Dadurch wird beim Scrollen kein kompletter Dokumentexport mehr benoetigt.
  Eine abschliessende Leerzeile nach einem Zeilenumbruch erhaelt eine eigene
  Nummer.
- Nach einem Absturz beim Aktivieren mit einer grossen Datei wurde der
  Nummernstreifen auf sichtbare Zeilen begrenzt. DEV- und PROD-Builds sind
  erfolgreich.
- Der Nutzer hat am 13.10.2026 auf dem Pegasos2 mit der 6-MB-Datei (rund
  100.000 Zeilen) bestaetigt, dass der Nummernstreifen beim Scrollen mit
  Cursortasten und Scrollleiste die richtigen Nummern zeigt. Die Scrollleiste
  meldet ihre Position zusaetzlich an den Editor zurueck, weil AvibeEditor.mcc
  sie intern per `MUIM_NoNotifySet` weitergibt; ausserdem gleicht
  `AvibeEditorSyncLineNumbers()` den Streifen nach jedem Durchlauf der
  Ereignisschleife mit der ersten sichtbaren Zeile ab. Der Streifen ist 7
  Zeichen breit (bis 9.999.999 Zeilen).
- Die linke Projektspalte verwendet jetzt `NListtree.mcc`, eingebettet in
  `NListview.mcc` fuer Listenansicht und Scrollleisten. Bis die Projektfunktion
  umgesetzt ist, bleibt der Baum leer.
  `NList.mcc`, `NListview.mcc` und `NListtree.mcc` werden als verwendete
  Anwendungsklassen registriert.
- Im Menue `Suchen` sind jetzt `Suchen...`, `Weitersuchen` und `Ersetzen...`
  mit `MUIM_AvibeEditor_Search` und `MUIM_AvibeEditor_Replace` verdrahtet. Der
  Suchdialog bietet Such- und Ersetzungsfelder sowie Rueckwaertssuche,
  Gross-/Kleinschreibung, Umbruch am jeweils anderen Dokumentende und die
  Editor-Modi Normal/DOS-Muster. `Ersetzen` ersetzt den markierten Treffer; bei
  wiederholter Suche wird der naechste Treffer markiert. Ersetzen aller
  Treffer sowie Suche in Auswahl, ganze Woerter und Regex sind noch nicht
  enthalten.
- DEV- und PROD-Builds sind lokal erfolgreich. Der Nutzer hat den Editoraufbau
  und die Spaltenproportion auf dem Pegasos2 als passend bestaetigt. Weitere
  Laufzeittests fuer Dateifunktionen, Bearbeiten-Menue und 6-MB-Datei bleiben
  noch offen.

### Fehleranalyse und behobene Ursache (12.10.2026)

Das Fenster wurde zunaechst mit einem MUI-Innenmass von 1100 x 256 statt
1100 x 700 geoeffnet. Der Bildschirm war 1280 x 720 gross; er war also nicht
die Ursache. Die Fensterattribute fuer Breite und Hoehe waren gesetzt, aber
MUI berechnet die zulaessige Fenstergeometrie auch aus dem Min/Max-Verhalten
des gesamten Inhaltslayouts.

Die Seitenleisten und Registerseiten enthielten Textobjekte mit fester
Texthoehe. Vertikale Gewichte allein machten diese Inhalte nicht dehnbar, und
die gesetzten Maximalhoehen hoben die feste Groesse der Kinder nicht auf.
Gewichtete `RectangleObject`-Fuellobjekte geben den betroffenen Bereichen
dehnbaren Inhalt. Dadurch kann das Layout die angeforderte Hoehe aufnehmen.

**Ergebnis:** Auf dem Pegasos2 mit AmigaOS 4.1 wurde anschliessend bestaetigt,
dass das Fenster mit 1100 x 700 geoeffnet wird.

Betroffene Quelldateien:

- `src/avibe_windows.c` – Fuellobjekte in den Seitenleisten und Registerseiten;
  hier werden auch die Startmasse 1100 x 700 gesetzt.
- `src/avibe_editor.c` – Gewicht fuer das mehrzeilige Editor-Objekt.
- `src/main.c` – DEV-Laufzeitprotokoll fuer Bildschirm- und Fenstermasse zur
  Diagnose.

## Editor: AvibeEditor.mcc (eigene Klasse mit Zeilennummernrand)

- `editor_mcc/` enthaelt `AvibeEditor.mcc`, eine geaenderte Kopie von
  TextEditor.mcc (LGPL 2.1, siehe `editor_mcc/AVIBE-CHANGES.md`). Sie kennt den
  Zeilennummernrand selbst (`MUIA_AvibeEditor_LineNumbers`,
  `MUIA_AvibeEditor_LineNumberDigits`); die Nummern werden zusammen mit dem Text
  gezeichnet und folgen Scrollen und Bearbeiten ohne Abgleich in der
  Anwendung.
- Bauen: `cd editor_mcc/mcc && make OS=os4` (Release, `-Os`; Debug-Build mit
  `make OS=os4 debug`, danach vor dem Release-Bau `make OS=os4 clean`), danach
  `bin_os4/AvibeEditor.mcc` nach `MUI:Libs/MUI/` kopieren. Der Build lief am
  15.10.2026 auf dem Zielrechner erfolgreich durch (nur Warnungen aus dem
  Originalcode).
- Die Anwendung verwendet `AvibeEditor.mcc` statt des frueheren Textfeldes; ohne die
  installierte Klasse startet sie nicht. Das Menue `Ansicht >
  Zeilennummern` setzt nur noch das Attribut am Editor. Seit der Ansicht-Erweiterung
  liegt der Eintrag im Menue `Ansicht > Zeilennummern`.
- Entfallen sind der zweite, schreibgeschuetzte Editor als Nummernstreifen, die
  Zeilenzaehlung per Textexport, der Abgleich in der Ereignisschleife und der
  Timer fuer das verzoegerte Aktualisieren (`avibe_debounce.c` bleibt im Build,
  wird aber nicht mehr benutzt). Die Beschreibungen des Nummernstreifens oben
  im Abschnitt zu AvibeEditor.mcc sind damit historisch.
- Laufzeittest auf dem Pegasos2 mit der neuen Klasse steht aus (Rand ein/aus,
  Scrollen mit Cursortasten und Scrollleiste, 6-MB-Datei, Wachsen ueber 9999
  Zeilen, Laden/Neu).

## Mehrere Dokumente

- Beliebig viele Dokumente (hoechstens 32) sind gleichzeitig offen. Ueber dem
  Editor sitzt eine Reiterleiste: ein Reiter pro Dokument mit Dateiname (bei
  Aenderungen mit `*`) und einem `x` zum Schliessen. Jedes Dokument hat einen
  eigenen `AvibeEditor`, damit Undo, Cursor, Scrollposition, Faltungen und
  Zeilenende pro Dokument erhalten bleiben (`src/avibe_workspace.c`).
- `Neu` und `Oeffnen...` legen einen neuen Reiter an. Ein noch unberuehrtes,
  unbenanntes Dokument wird dabei wiederverwendet. Ist eine Datei schon offen
  (auch ueber einen anderen Pfad, geprueft mit `SameLock`), wird nur ihr Reiter
  aktiviert.
- Menue `Datei`: `Alle speichern`, `Dokument schliessen` (Amiga-W; fragt bei
  Aenderungen nach, das letzte Dokument wird durch ein leeres ersetzt).
  Menue `Dokumente`: `Naechstes Dokument` (Amiga-.) und `Vorheriges Dokument`
  (Amiga-,).
- Beim Beenden fragt die Anwendung fuer jedes geaenderte Dokument nach.
- Sitzung: Beim Beenden werden die Pfade der offenen Dokumente und der aktive
  Reiter in `ENVARC:AvibeCoder.session` gemerkt und beim naechsten Start
  wieder geoeffnet (nicht mehr vorhandene Dateien werden uebersprungen,
  unbenannte Dokumente werden nicht gemerkt).
- Zeilennummern und Leerzeichen-Anzeige (Menue `Ansicht`) gelten fuer alle
  Dokumente. Suchen und Ersetzen arbeiten im aktiven Dokument.
- Nicht auf dem Pegasos2 getestet.

## Ansicht, Tabs und Zeilenende

- Menue `Ansicht` (zwischen `Suchen` und `Projekt`): `Zeilennummern` und
  `Leerzeichen und Tabs anzeigen` (jeweils ein/aus).
- `MUIA_AvibeEditor_ShowWhitespace` (in `AvibeEditor_mcc.h`): zeichnet beim
  Darstellen jeder Zeile einen Punkt fuer jedes Leerzeichen und einen Pfeil
  fuer jeden Tab ueber den Text (`DrawWhitespace()` in
  `PrintLineWithStyles.c`, Farbe: Schattenfarbe des Separators). Der Text
  bleibt unveraendert.
- Tabs bleiben im Editor echte Tab-Zeichen (`MUIA_AvibeEditor_ConvertTabs =
  FALSE`): Beim Laden werden sie nicht mehr in Leerzeichen umgewandelt, die
  Tab-Taste fuegt ein Tab-Zeichen ein, beim Speichern bleiben Tabs erhalten
  (wichtig z. B. fuer Makefiles). Ein Tab ist so breit wie `TabSize`
  Leerzeichen (Standard 4), nicht auf Tabstops ausgerichtet.
- Zeilenende: Beim Oeffnen wird LF, CRLF oder CR erkannt (bei Mischformen die
  haeufigste Art, Anzeige `(gemischt)`), in der Statuszeile angezeigt und beim
  Speichern wieder geschrieben. Neue Dokumente verwenden LF.
- Code-Folding (Stufe 1, `MUIA_AvibeEditor_Folding`, immer aktiv, kein Menueeintrag): Im Rand erscheint neben der Zeilennummer ein Dreieck an
  Zeilen, die einen Klammerblock `{ ... }` oder einen `region`-Block
  (`// region` ... `// endregion`, auch mit `/*` oder `#`) beginnen. Klick auf
  das Dreieck klappt den Block ein; die Kopfzeile zeigt dann eine Box mit
  `...`, die Zeilennummern springen ueber den Block. Der Text bleibt
  unveraendert (Speichern, Suchen im Dateiinhalt usw. sehen alle Zeilen).
  Aendern in der Kopfzeile oder direkt neben einem eingeklappten Block,
  Aendern einer Auswahl, die einen Block beruehrt, Einfuegen und
  Rueckgaengig klappen alle Bloecke wieder auf. Ein Suchtreffer in einem
  eingeklappten Block klappt diesen auf; Cursorspruenge (Lesezeichen,
  Cursorposition setzen) landen nie in versteckten Zeilen. Die Statuszeile
  zeigt die echte Zeilennummer und die Zahl der Faltungen (`n gefaltet`).
  Beim Oeffnen/Neu sind alle Bloecke aufgeklappt. Stufe 3: Zeilen, nach
  denen tiefer eingerueckter Text folgt (und die nicht auf `;` oder `,`
  enden), sind ebenfalls faltbar (Tab = 8 Spalten; Prioritaet: Marker,
  Klammern, Einrueckung). Menue `Ansicht > Alles einklappen` / `Alles
  ausklappen` (`MUIM_AvibeEditor_FoldAll` / `..._UnfoldAll`); Alles einklappen
  faltet die aeusserste Ebene. Siehe `editor_mcc/FOLDING-KONZEPT.md`.
  Stufe 3 nicht getestet.
- Nicht auf dem Pegasos2 getestet: Pfeile/Punkte beim Scrollen und mit
  Auswahl, Tabs laden/speichern, Tab-Taste, Cursorposition hinter Tabs.

## Shell im Reiter "Terminal (Shell)" (Weg A)

Der Reiter enthaelt eine Befehlszeile mit Ausgabefenster (`src/avibe_shell.c`, `inc/avibe_shell.h`):

- Unten die Eingabezeile, darueber die Ausgabe (schreibgeschuetzter Editor). Return fuehrt den Befehl aus.
- Jeder Befehl laeuft als eigener AmigaDOS-Prozess (`SystemTags`, asynchron). Seine Ausgabe geht ueber eine `PIPE:` an einen Hilfsprozess und erscheint waehrend der Laufzeit; die Oberflaeche bleibt bedienbar.
- Startordner ist der Ordner des aktiven Dokuments. `cd <Ordner>` aendert ihn dauerhaft fuer die Shell; `cls`/`clear` leert die Ausgabe.
- Pfeil hoch/runter blaettert im Verlauf (50 Eintraege), Ctrl-C in der Eingabezeile oder der Knopf `Abbrechen` sendet Ctrl-C an den Befehlsprozess, `Leeren` loescht die Ausgabe.
- Es laeuft immer nur ein Befehl gleichzeitig.
- Steuerzeichen und Escape-Folgen (Farben, Cursorsteuerung) werden aus der Ausgabe entfernt.
- Grenzen: Programme mit Bildschirmsteuerung oder Eingabe (more, ed, Rueckfragen) funktionieren nicht, ihr Eingabekanal ist `NIL:`. Der Rueckgabewert des Befehls wird nicht angezeigt. Eine echte Terminal-Emulation (Weg B) ist spaeter moeglich.
- Voraussetzung: `PIPE:` muss gemountet sein.
- Status: nicht gebaut und nicht getestet (kein Cross-Compiler im Workspace).

## Suchen und Ersetzen

Menue `Suchen > Suchen und Ersetzen...` (Shortcut F) oeffnet das Such-Fenster (`src/avibe_findall.c`, `inc/avibe_findall.h`). Der fruehere einfache Dialog (`avibe_search`) und `Weitersuchen` sind entfallen.

- Bereich: `Aktuelles Dokument`, `Offene Dokumente` (Stand im Editor, auch ungespeichert), `Dateien auf Platte` oder `Projektordner` (Ordner ueber einen Dateidialog, Dateimuster wie `#?.(c|h|md|txt)`, optional Unterordner bis Tiefe 16). Der Ordner wird mit dem Ordner des aktiven Dokuments vorbelegt.
- `Projektordner` (auch ueber Menue `Bearbeiten > Im Projekt suchen...`): durchsucht den geoeffneten Projektordner samt allen Unterordnern (Dateimuster wie sonst, Standard `#?`). Uebersprungen werden `*.info`, `*.o`, `*.d`, `*.bak` und `build.log`. Die Trefferliste zeigt Pfade relativ zum Projektordner. `Alle ersetzen` funktioniert hier wie bei `Dateien auf Platte` (mit optionaler `.bak`-Kopie). Ohne Projekt meldet das Fenster das.
- `Alle suchen`: Die Treffer erscheinen im Reiter `Ausgaben` als `Datei:Zeile: Text` (eine Zeile je Trefferzeile, hoechstens 5000). Doppelklick springt zum Treffer; Dateien auf Platte werden dabei geoeffnet. Binaerdateien und Dateien ueber 8 MB werden uebersprungen. Dateien, die schon offen sind, zaehlen mit dem Stand des Editors.
- `Alle ersetzen`: zaehlt zuerst, zeigt die Trefferliste und fragt nach (Anzahl Treffer und Dateien). Offene Dokumente werden ueber den Editor ersetzt und lassen sich rueckgaengig machen; Dateien auf Platte werden direkt geschrieben, auf Wunsch mit `.bak`-Kopie. Danach meldet ein Dialog die Zahl der Ersetzungen.
- Optionen: Gross-/Kleinschreibung und der Suchmodus `Normal`, `Regulaerer Ausdruck` oder `DOS-Muster` (nur Suchen, zeilenweise).
- Regulaere Ausdruecke (`src/avibe_regex.c`, eigene Engine ohne SDK-Abhaengigkeit, zeilenorientiert): Literale, `.`, `[abc]`, `[a-z]`, `[^abc]`, `\d \D \w \W \s \S`, `\b \B`, `^` und `$` (Zeilenanfang/-ende, auch bei CRLF), Gruppen `( )` und `(?: )`, Alternative `|`, Wiederholungen `* + ? {n} {n,} {n,m}` auch traege (`*?`), Escapes `\n \t \r \xHH`. Nicht moeglich: Rueckverweise im Muster, Lookahead; `.` und negierte Klassen treffen keinen Zeilenumbruch. Im Ersetzungstext gelten im Regex-Modus `$1` bis `$9`, `$0` oder `$&` (ganzer Treffer), `$$`, `\n \t \r \\`. Ist ein Ausdruck zu aufwendig (zu viele Schritte), wird abgebrochen und nichts ersetzt. Ersetzen in offenen Dokumenten ersetzt im Regex-Modus den ganzen Text in einem Schritt (Rueckgaengig stellt den alten Text wieder her; eingeklappte Bloecke werden dabei aufgeklappt).
- Test der Engine auf dem Entwicklungsrechner: `gcc -Wall -Wextra -Iinc -Itests/stub -o /tmp/regex_test tests/regex_test.c src/avibe_regex.c && /tmp/regex_test` (hier bestanden alle Faelle, auch mit AddressSanitizer).
- Status: nicht gebaut und nicht getestet (kein Cross-Compiler im Workspace).

## Dateioperationen im Projektbaum

Menue `Projekt` (nach `Projektbaum aktualisieren`; `src/avibe_treeops.c`, `inc/avibe_treeops.h`): `Neue Datei...` (55), `Neuer Ordner...` (56), `Umbenennen...` (57), `Loeschen...` (58). Der Eintrag wird im Projektbaum gewaehlt.

- `Neue Datei...`/`Neuer Ordner...` legen im gewaehlten Ordner an (bei gewaehlter Datei in deren Ordner, ohne Auswahl im Projektordner). Eine neue Datei wird leer angelegt und sofort im Editor geoeffnet. Der Name wird mit `AvibeProjectValidName` geprueft (1 bis 100 Zeichen, keine `: / " # ? * ( ) | %`, keine Leerzeichen am Rand); gibt es den Namen schon, passiert nichts.
- `Umbenennen...` benennt Datei oder Ordner um; eine zugehoerige `.info`-Datei wird mitbenannt. `Loeschen...` fragt nach; Ordner muessen leer sein, die `.info`-Datei wird mitgeloescht.
- Beides wird verweigert, solange die Datei (oder eine Datei im Ordner) im Editor offen ist.
- Danach liest der Baum neu ein. Reine Pruefungen (`AvibeProjectValidName`, `AvibeProjectIsInside`, `AvibeProjectParentPath`, `AvibeProjectBaseName`, `AvibeProjectSkipSearchName`) sind in `tests/projectfile_test.c` getestet.
- Status: nicht gebaut und nicht getestet auf dem Amiga.

## Ordner importieren

Menue `Projekt > Ordner importieren...` (ID 59; `src/avibe_import.c`, `inc/avibe_import.h`) macht einen vorhandenen Quellcode-Ordner ohne `Avibe.project` zum Avibe-Projekt. Es wird nichts verschoben oder entpackt (Archive muessen vorher entpackt sein).

- Nach der Ordnerwahl zeigt ein Dialog, wie viele C-Dateien und Ordner mit Headern gefunden wurden und was mit dem Makefile geschieht.
- `Avibe.project` entsteht mit dem Ordnernamen als Projektname, Typ `import`, make-Befehl `make`.
- Ein vorhandenes fremdes `Makefile` wird zu `Makefile.old` umbenannt (belegt: `Makefile.old2` bis `Makefile.old9`). Ein frueheres Avibe-Makefile wird ersetzt. Gab es keins, wird eines erzeugt.
- `exclude=` in `Avibe.project` (Pfade durch Komma getrennt, z. B. `exclude=tests,library`) laesst Ordner und Dateien im Makefile weg. Der Import traegt Ordner namens `tests`, `test`, `example(s)`, `stub(s)`, `build`, `doc(s)` selbst ein (sie stehen im Dialog und im Log) und warnt, wenn mehrere Dateien `main(` definieren (Heuristik `AvibeProjectHasMain`). Nach einer Aenderung der Liste: "Projektbaum aktualisieren".
- `include=` in `Avibe.project` (Pfade durch Komma getrennt, z. B. `include=library/include,library/src`) nimmt zusaetzliche Ordner als `-I` auf, auch aus Ordnern, die per `exclude=` ausgelassen sind (deren Header werden sonst nicht gefunden). Der Import kennt dafuer keinen Vorschlag.
- Das Makefile (`AvibeGenMakefileEx`) listet alle `*.c` im Ordner bis Tiefe 6 (hoechstens 400) und nimmt jeden Ordner mit `*.h` als `-I`-Pfad (hoechstens 100) sowie `-Iinc`. Dateien und Ordner mit Leerzeichen oder Sonderzeichen im Namen (`AvibeGenSafeMakePath`) kommen nicht hinein; Namen mit Punkt am Anfang auch nicht. "Projektbaum aktualisieren" liest die Quellen neu ein.
- Danach liegt `Avibe-Import.log` im Ordner: was umbenannt und angelegt wurde, alle C-Dateien, Include-Ordner, Uebersprungenes, Hinweise. Schlaegt etwas fehl, wird der Anfangszustand wiederhergestellt (altes Makefile zurueck, `Avibe.project` weg) und das Log nennt den Grund.
- Tests: `tests/projectgen_test.c` (Makefile mit Include-Ordnern, Namenspruefung). Status: auf dem Amiga nicht gebaut und nicht getestet.

## Start-Pruefung der Klassen

`AvibeCheckClasses()` (`src/avibe_check.c`) prueft vor dem Start mit `MUI_GetClass()`, ob `AvibeEditor.mcc`, `NList.mcc`, `NListview.mcc` und `NListtree.mcc` vorhanden sind. Sind alle da, startet das Programm ohne Anzeige. `AvibeEditor.mcc` wird nicht mehr benoetigt (die Shell-Ausgabe nutzt ebenfalls `AvibeEditor.mcc`). Fehlt etwas, erscheint ein Fenster mit den fehlenden Klassen und dem Hinweis, was zu installieren ist; danach beendet sich das Programm. `Aboutbox.mcc` ist optional und wird nicht geprueft.
- Status: nicht gebaut und nicht getestet.

## Version und Aboutbox

- Die Programmversion steht nur in `inc/avibe_version.h`
  (`AVIBE_VERSION_MAJOR`, `AVIBE_VERSION_MINOR`, `AVIBE_VERSION_DATE`). Daraus
  entsteht `AVIBE_VER_STRING` (`$VER: Avibe_Coder 0.1 (13.10.2026)`), den
  `src/main.c` als `MUIA_Application_Version` verwendet. Dort stehen auch
  `AVIBE_AUTHOR`, `AVIBE_COPYRIGHT` (ISO Latin1, `\251`) und
  `AVIBE_DESCRIPTION`.
- `Hilfe > Ueber Avibe Coder...` oeffnet eine nicht modale `Aboutbox.mcc`
  (MUI5). Sie liest Name, Version, Autor, Copyright und Beschreibung aus den
  `MUIA_Application_#?`-Attributen; als Logo dient das Programm-Icon. Unter
  "Acknowledgements" nennt sie TextEditor.mcc und die NList-Klassen
  (`AvibeCreateAboutWindow()` in `src/avibe_windows.c`).
- Die Klasse ist optional und steht nicht in `MUIA_Application_UsedClasses`:
  das Fenster wird nach dem Start per `OM_ADDMEMBER` angefuegt. Fehlt
  `Aboutbox.mcc`, startet Avibe Coder trotzdem und der Menuepunkt zeigt eine
  Meldung.
- Der Nutzer hat am 13.10.2026 auf dem Pegasos2 bestaetigt, dass Build und
  Aboutbox funktionieren.

## Roadmap

Stand 31.10.2026 (Version 0.8). Die Grundlage ist `festlegeung_Avibe.txt` (Makefile mit `make dev`/`make prod`, eigene Funktionen in `avibe.library`, eigene Header in `inc/`, Quelltexte in `src/`).

### Erledigt

- **Editor:** eigener Editor `AvibeEditor.mcc` (Zeilennummern, Code-Folding, mehrere Dokumente, Suchen/Ersetzen mit Regex), Einstellungsfenster, Sicherungen und automatisches Sichern.
- **Syntax:** `avibe.library` mit Faerbung fuer C/C++, AmigaShell, ARexx, Makefile, Assembler, Lua, Python 2.5, AmigaGuide, HTML, Hollywood (`.hws`: ohne Gross-/Kleinschreibung, 40 Schluesselwoerter, ca. 1040 Befehle aus dem Handbuch 11.0, `@`-Anweisungen als Praeprozessor, `#NAME` als Konstante, `;` und Blockkommentar, `[[...]]`-Strings mehrzeilig); Listen Fkt, Str, Sym. In C/C++ zusaetzlich AmigaOS-Typen (Node, Window, ...IFace), Tag-/Flaggennamen (`MUIA_Window_Title`, `WA_Title`) als Konstanten und MUI-Baumakros (`VGroup`, `Child`, `End`) als Funktionen. Neue Sprachen im Menue Ansicht > Syntax-Sprache; `.guide`/`.amigaguide` und `.html`/`.htm`/`.xhtml`/`.xml` werden automatisch erkannt. AmigaGuide: Befehle (`@node`...) als Praeprozessor, Knotennamen als Marke, `@{...}`-Attribute als Schluesselwort, `@rem` als Kommentar (Amiga-/ nutzt `@rem`). HTML: Tags, Attribute, Werte, Kommentare (mehrzeilig), Entities; kein eingebettetes JavaScript/CSS. Test: `tests/langs_test.c` (Aufruf in der Kopfzeile), `avibe.library` und das Programm neu bauen.
- **Shell:** eingebaute Befehlszeile im Reiter Terminal (Shell).
- **Projekte:** Projektbaum, Projektassistent mit Vorlagen (leer, C-Programm, MUI-Anwendung, statische Bibliothek, AmigaOS-Bibliothek `.library`), erzeugtes Makefile, Ordner importieren (fremder Quellcode wird zum Projekt), Suche im ganzen Projekt, Dateioperationen im Projektbaum (neue Datei, neuer Ordner, umbenennen, loeschen).
- **Build:** Bauen/Aufraeumen/Starten, Ausgabe im Reiter Build, Fehler und Warnungen anklickbar im Reiter Debugging Infos, `build.log` im Projektordner, Compiler- und SDK-Konfiguration (global und pro Projekt).

### Offen (laut Festlegung)

- **Plugins** (`avibe_plugins`): Schnittstelle fuer Erweiterungen in `avibe.library`. Noch nichts umgesetzt.

### Ideen (noch nicht festgelegt)

Sie stehen hier als Vorschlaege; welche davon kommen und in welcher Reihenfolge, entscheidet der Nutzer.

- Debugging: Absturzmeldungen (Grim Reaper) im Reiter anzeigen, spaeter Debugger.
- Mehrere Projekte: Liste zuletzt benutzter Projekte, Wechsel per Menue.
- Weitere Projektvorlagen (z. B. MUI-Klasse, Commodity, Datatype).
- Codevervollstaendigung auf Basis der Symbolliste.
- Terminal: echte Eingabe fuer Programme (heute `NIL:` als Eingabe).
- `dist/LIESMICH.txt` vor einer Weitergabe fertigstellen (Kontakt und Lizenz sind noch Platzhalter).

## Verifiziertes DEV-Logging

- Auf einem realen Pegasos2 mit AmigaOS 4.1 erfolgreich getestet.
- `make dev` erzeugt eine Testversion mit Zeitstempel im Dateinamen.
- Die zugehoerige Laufzeit-Logdatei liegt neben der Testversion.
- Protokolliert werden Programmstart, Intuition- und MUI-Initialisierung,
  Erstellung der MUI-Objekte, Oeffnen des Fensters, Aufraeumen und Programmende.
- Die Logdatei wurde nach dem Schliessen der Anwendung erfolgreich ausgelesen.
- Die Produktionsversion ohne DEV-Logging ist noch separat zu testen.


## Verifizierte Versions-API von avibe.library

- Die Versions-API wurde in einem isolierten Testaufbau erfolgreich gebaut.
- Die Testbibliothek wurde auf einem realen Pegasos2 mit AmigaOS 4.1 ausgefuehrt.
- Das Testprogramm konnte `avibe.library` oeffnen und das Interface `main`
  in Version 1 beziehen.
- `GetVersion()` liefert `1`.
- `GetVersionString()` liefert:
  `avibe.library 1.0`
  `Copyright 2026 Christian Foltin`
- `GetVersionInfo()` liefert erfolgreich die Versionsinformationen.
- Gemeldete Werte: Bibliotheksversion 1.0, API-Version 1.0,
  Interface `main` Version 1 und ABI-Version 1.
- Die gemeldete Groesse von `AvibeVersionInfo` betraegt 44 Bytes.
- Interface und Bibliothek wurden nach dem Test wieder freigegeben.
- Der Test bestaetigt die Versionsfunktionen und den verwendeten Ladeweg.
  Die Produktionsintegration und weitere Bibliotheksfunktionen sind damit
  noch nicht verifiziert.
- Die Testdateien liegen separat unter `version-api-test/`.
  Sie sind keine freigegebene Produktionsbibliothek.

## Weiterer Entwicklungsplan

1. Die Entwicklung am Hauptprogramm und an der MUI-Oberflaeche fortsetzen.
2. Die `AvibeEditor.mcc`-Integration auf dem Pegasos2 validieren und darauf
   aufbauend Editorfunktionen fuer eine IDE entwickeln.
3. Erfolgreich getestete Funktionen in dieser README dokumentieren.
4. `avibe.library` erst dann in den regulaeren Build integrieren, wenn
   eine konkrete Funktion sie benoetigt.
5. Die Bibliotheksintegration insbesondere bei der Syntaxhervorhebung
   (`avibe_highlight`) und gegebenenfalls bei Plugins (`avibe_plugins`)
   wieder aufnehmen.

## Aktueller Arbeitsfokus

- Hauptprogramm von Avibe Coder weiterentwickeln.
- Die funktionierende MUI-Grundoberflaeche erhalten.
- `src/main.c` und das Root-Makefile nur nach ausdruecklicher Abstimmung
  aendern.
- Die isolierte Versions-API-Testbibliothek nicht als Produktionsbibliothek
  verwenden.

## Editor mit eigener Konfiguration (Branch `editor-eigene-config`)

`AvibeEditor.mcc` hat eine eigene Konfiguration und liest keine Einstellungen einer fremden Prefs-Klasse mehr. Die Konfigurations-IDs heissen `MUICFG_AvibeEditor_*` (Werte `0xad000a50`..`0xad000a6f`, Standardwerte in `editor_mcc/mcc/avibe_config.h`); die Klasse fordert kein `TextEditor.mcp` mehr an, die Warnung ueber eine inkompatible Tastenbelegung (`CONFIG_VERSION`) entfaellt. Damit gelten die Standardwerte: Tabbreite 4, Standardfarben, System-Festbreitenschrift, Standard-Tastenbelegung. Eine eigene Einstellungsseite (`AvibeEditor.mcp` oder der Menuepunkt "Editor-Einstellungen") ist der naechste Schritt, wenn Farben, Tabbreite oder Tasten einstellbar sein sollen. Die API-Namen `MUIA_TextEditor_*` bleiben unveraendert (die App und der Quelltext nutzen sie weiter). Im Programm und in `LIESMICH.txt` wird `TextEditor.mcc` nicht mehr genannt; die LGPL-Hinweise bleiben in `LIESMICH.txt`, `COPYING`, `AVIBE-CHANGES.md` und den Quelltext-Kopfzeilen.

## Einstellungsfenster (Stufe 1)

Menue `Einstellungen > Einstellungen...` (`AVIBE_MENU_PREFS`) oeffnet das Fenster `Avibe Einstellungen` (`src/avibe_prefs.c`, `inc/avibe_prefs.h`). Aufbau nach Skizze: Kopfzeile, links die Seitenliste (`Allgemein`, `Editor`, `Development`), rechts die gewaehlte Seite (`MUIA_Group_PageMode`), unten `Anwenden`, `Speichern` (links) und `Zuruecksetzen` (rechts). `Allgemein` und `Development` sind noch leer.

Seite `Editor`: Tabbreite (2-12), Schriftart (Festbreitenschrift ueber den ASL-Schriftdialog, Knopf `Waehlen...`) und -groesse (4-48), Textfarbe, Hintergrund und Auswahl (`Poppen.mui`, MUI-Stiftangaben), Cursorbreite (1-6) und Cursor blinkt (alle 250 ms).

- Die Werte stehen in `ENVARC:AvibeCoder.prefs` (`schluessel=wert`, ungueltige Werte werden begrenzt). Ohne Datei gelten die Standardwerte (Tabbreite 4, Systemschrift, `m5`/`m2`/`m6`, Cursorbreite 6, kein Blinken).
- Sie gehen als `MUIA_AvibeEditor_Settings` (`struct AvibeEditorSettings`) an jeden Editor, auch an die Shell-Ausgabe. Neue Editoren erhalten sie beim Anlegen (`AvibeEditorCreate`).
- `Anwenden` setzt das Attribut an allen offenen Editoren und schliesst/oeffnet das Hauptfenster (`AvibeApplyPrefs()` in `main.c`), weil der MCC die Werte beim `MUIM_Setup` liest. `Speichern` wendet ebenfalls an und schreibt die Datei. `Zuruecksetzen` aendert nur die Maske. Beim erneuten Oeffnen zeigt die Maske die zuletzt angewendeten Werte.
- Der Schriftdialog blockiert wie der Dateidialog; die MUI-Warteschlange wird danach mit `AvibeDrainAfterDialog()` abgeglichen.
- Nicht gebaut/getestet. Unsicher: Poppen-Farben mit `MUIA_Pendisplay_Spec` setzen/lesen, Neuaufbau durch Fenster schliessen/oeffnen (Fokus, Position), Schriftname-Format (`name/groesse` im MCC).

### Shell mit eigenen Einstellungen

Die Seitenliste hat jetzt die Eintraege `Allgemein`, `Editor`, `Shell`, `Development`. Die Seite `Shell` enthaelt dieselben Felder wie `Editor` (ohne Tabbreite); ihre Werte gelten nur fuer die Shell-Ausgabe (`AvibePrefsShellSettings()`, in `avibe_shell.c` verwendet), die des Editors nur fuer die Dokumente (`AvibePrefsEditorSettings()`). In `ENVARC:AvibeCoder.prefs` stehen die Shell-Werte mit dem Praefix `shell_` (`shell_fontname=...`). Die Seiten werden von `AvibePrefsBuildPage()` aufgebaut; `Zuruecksetzen` wirkt nur auf die gerade sichtbare Seite; die Schriftdialoge haben die ReturnIDs 324 (Editor) und 325 (Shell). Nicht gebaut/getestet.

## Einstellungen: Seite "Allgemein"

Die Seite `Allgemein` (`struct AvibeGeneralPrefs`, `AvibePrefsGeneral()` in `src/avibe_prefs.c`) ersetzt den Platzhalter. Alle Werte stehen in `ENVARC:AvibeCoder.prefs` (Schluessel ohne Praefix, z. B. `restoresession=1`); `Anwenden` setzt sie in der laufenden Sitzung, `Speichern` schreibt die Datei.

| Einstellung | Wirkung | Stelle im Code |
| --- | --- | --- |
| Sitzung merken | Dokumente beim Beenden merken / beim Start oeffnen | `main.c` (`restoreSession`) |
| Fenster merken | Position und Groesse; beim Beenden in die Datei (`AvibePrefsSaveState`) | `main.c`, `avibe_prefs.c` |
| Seite unten | Standardreiter (Info, Ausgaben, Debugging Infos, Terminal) | `main.c` (`findAll.bottomPages`) |
| Zeilennummern, Leerzeichen, Folding beim Start | Anfangszustand der Editoren und der Menuehaken | `workspace.c`, `avibe_editor.c`, `main.c` |
| Zeilenende neuer Dokumente | LF oder CRLF (`doc->eol`); geoeffnete Dateien behalten ihr erkanntes Zeilenende | `workspace.c` |
| Sicherungskopie | `<datei>.bak` beim Speichern (`AvibeFileBackup`); scheitert das Schreiben, wird die alte Datei zurueckbenannt | `avibe_document.c`, `avibe_file.c` |
| Aufraeumen | Leerzeichen/Tabs am Zeilenende entfernen, Datei mit `\n` abschliessen (nur im gespeicherten Text) | `avibe_document.c` (`AvibeDocumentNormalizeText`) |
| Startordner der Dateidialoge | zuletzt benutzter oder fester Ordner (`AvibePrefsInitialPath`, `AvibePrefsRememberPath`, `lastdir=`) | `workspace.c`, `avibe_document.c` |
| Beenden ohne Nachfrage | Dokumente mit Dateinamen werden gespeichert; unbenannte fragen weiter | `workspace.c` (`AvibeWorkspaceConfirmQuit`) |
| Automatisch sichern | alle N Minuten (0 = aus) in `ENVARC:AvibeCoder.recover/` (`docN.txt`, `index.txt`) | `avibe_autosave.c` |

Automatisches Sichern: `timer.device` liefert den Takt (`AvibeAutosaveInit`, Signalmaske in der `Wait()`-Schleife von `main.c`), `AvibeAutosavePoll()` schreibt die geaenderten Dokumente. Die Originaldateien werden nie angefasst. Beim normalen Beenden loescht `AvibeAutosaveClear()` die Sicherungen; findet `AvibeAutosaveRecover()` beim Start welche, fragt es und oeffnet sie als geaenderte Dokumente (`AvibeWorkspaceAddRecovered`, Zeilenende dabei LF). Nicht gebaut/getestet. Unsicher: `AllocSysObjectTags(ASOT_IOREQUEST ...)` fuer timer.device, `MUIA_Window_LeftEdge/TopEdge/Width/Height` beim Start, `CreateDir` auf `ENVARC:`.

## Syntax-Highlighting (Branch `syntax-highlighting`)

Stand: der Tokenizer ist fertig und auf dem Entwicklungsrechner getestet; die Bibliothek, die Editor-Anbindung und die Einstellungsseite fehlen noch.

- `library/src/avibe_highlight.c`, `library/include/avibe_highlight.h`: zeilenweiser Tokenizer, reines C ohne Amiga-SDK. Sprachen: C/C++, AmigaShell, ARexx, Makefile, Assembler (68k/PowerPC), Lua, Python 2.5 (Triple-Quote-Strings ueber Zeilen, u/r-Praefixe, `print`/`exec` als Schluesselwoerter); Sprache nach Dateiname (`AvibeHighlightLanguageFromName`). Block-Kommentare, lange Strings und Fortsetzungszeilen laufen ueber einen Zustand von Zeile zu Zeile; aendert sich der Endzustand einer Zeile nicht, bleiben die folgenden Zeilen unveraendert (schnelles Nachfaerben).
- Tokenarten: Schluesselwort, Typ/Register, Zahl, String, Kommentar, Praeprozessor, Funktion, Variable, Marke, Konstante (`AVIBE_TOK_*`).
- Tests auf dem Entwicklungsrechner: `tests/highlight_test.c` (Tokenliste oder ANSI-Farben einer Datei) und `tests/highlight_fuzz.c` (Zufallsdaten unter ASan/UBSan, alle Sprachen). Aufrufe stehen in den Kopfzeilen der Dateien.
- Geplant: Funktionen in `avibe.library` (IDL, Interface), Faerbung im Editor (die App setzt die Farben, ohne dass sie ins Undo oder in die gespeicherte Datei gelangen), Seite "Syntax" im Einstellungsfenster mit einem Farbwaehler je Tokenart.

### avibe.library mit Highlighting bauen

Die Bibliothek wird jetzt aus dem Repository gebaut (vorher nur von Hand in `library/build-version-api/`): `make -C library` erzeugt `library/bin/avibe.library`, `make -C library test` das Testprogramm `library/bin/avibe_library_test`. Quellen: `library/src/` (`init.c` und `avibe_vectors.c` aus der idltool-Vorlage, `avibe_main.c` mit echtem `Obtain`/`Release` (Referenzzaehler; die Testversion lieferte nur 0), `avibe_version.c`, `avibe_highlight.c` (Tokenizer) und `avibe_highlight_api.c` (Interface-Funktionen)), Schnittstelle `library/include/interfaces/avibe.h`, Beschreibung `library/idl/avibe.xml`. Der Ordner `avibe_files/` mit den leeren idltool-Vorlagen entfaellt.

Neue Funktionen im Interface `main` (API 1.1, Bibliothek 1.1; die Version 1.0 mit den drei Versionsfunktionen bleibt kompatibel): `HighlightLine`, `HighlightLanguageFromName`, `HighlightLanguageName` (Beschreibung in `library/include/avibe_highlight.h`). Die Datei `library/src/avibe.library_rev.h` wird von Hand gepflegt.

Test auf dem Amiga: `avibe.library` nach `LIBS:` kopieren, `Avail FLUSH`, dann `avibe_library_test` starten: er zeigt Version/API, die Sprache zu Dateinamen und die Tokenliste von drei C-Zeilen (mit Kommentar ueber das Zeilenende hinweg).

### Syntax-Hervorhebung in der App

- `src/avibe_syntax.c`/`inc/avibe_syntax.h`: oeffnet beim Start `avibe.library` (API 1.1 noetig; fehlt sie, steht ein Hinweis im Log und der Text bleibt ungefaerbt). Pro Dokument gibt es einen Hook (`doc->syntaxHook`, `doc->language`), der den Editor ueber `MUIA_AvibeEditor_SyntaxHook` aufruft und die Zeilen ueber `IAvibe->HighlightLine` zerlegen laesst. Die Sprache folgt dem Dateinamen (`AvibeDocumentSetPath`, also nach dem Oeffnen und nach "Speichern unter").
- Nachfuehren nach dem Tippen: `AvibeSyntaxPoll()` in der Hauptschleife erkennt `MUIA_AvibeEditor_ContentsChanged`, wartet 300 ms Ruhe (`avibe_debounce`) und loest dann `MUIM_AvibeEditor_Colorize` aus. Ausgewertet wird immer das ganze Dokument; unveraenderte Farblisten werden nicht neu gezeichnet. Ab 8 MB Text bleibt der Rest ungefaerbt.
- Einstellungsseite "Syntax" (zwischen "Shell" und "Development"): Schalter und je ein Farbwaehler fuer Schluesselwort, Typ/Register, Zahl, Zeichenkette, Kommentar, Praeprozessor, Funktion/Befehl, Variable, Marke/Make-Ziel und Konstante. Gespeichert in `ENVARC:AvibeCoder.prefs` als `syn_enabled` und `syn_keyword` ... `syn_constant` (MUI-Stiftangabe `rRRRRRRRR,GGGGGGGG,BBBBBBBB`; Palettenstifte wie `m5` werden als Textfarbe behandelt). Standardfarben mittlerer Helligkeit, lesbar auf hellem und dunklem Hintergrund.
- `make release` legt `library/bin/avibe.library` mit ins Archiv, wenn es gebaut ist. `-Ilibrary/include` im Haupt-Makefile; der Header der Bibliothek heisst jetzt `avibe_lib_version.h`, damit er nicht mit `inc/avibe_version.h` kollidiert; der leere Platzhalter `inc/avibe_highlight.h` entfaellt.
- Nicht gebaut/getestet.

### Syntax-Sprache waehlen, AmigaShell-Befehle

- Menue Ansicht -> "Syntax-Sprache": Automatisch (nach Dateiendung), Text (keine Faerbung), C/C++, AmigaShell, ARexx, Makefile, Assembler, Lua, Python, AmigaGuide, HTML, Hollywood. Die Wahl gilt je Dokument (`doc->languageChoice`: 0 automatisch, sonst Sprache + 1; wird nicht in der Sitzung gespeichert). Die Haken im Menue folgen dem aktiven Dokument (Hauptschleife), das Auswaehlen ruft `AvibeSyntaxSetupDocument()`. Menue-IDs 400..411 (`AVIBE_MENU_LANG_FIRST`). Die Statuszeile zeigt nach dem Zeilenende die wirksame Sprache ("LF  |  C/C++").
- AmigaShell: die Befehlsliste (`shCommands`, 193 Eintraege) stammt aus der AmigaDOS-Befehlsreferenz im AmigaOS-Wiki (alle Befehle plus Systembefehle wie `setpatch`); Befehle werden nur an der Befehlsstelle (erstes Wort einer Zeile oder nach `run`, Umleitungen wie `>nil:` werden uebersprungen) als Funktion gefaerbt. Ablauf-/Bedingungswoerter (`if`, `else`, `endif`, `skip`, `lab`, `not`, `eq`, `gt`, `ge`, `exists`, `val`, `warn`, `error`, `fail`, `back`) bleiben Schluesselwoerter.
- Fehler gefunden und behoben: in `shDot` stand `key` vor `ket` und in `cTypes` `FLOAT` vor `FILE`; die Listen werden binaer durchsucht und muessen sortiert sein, die Eintraege wurden vorher nie gefunden. `python3 tests/check_highlight_lists.py` prueft das jetzt fuer alle Listen.

### Menue aufgeraeumt

Das Menue "Suchen" und das Menue "Dokumente" entfallen. "Suchen und Ersetzen..." (Shortcut F) steht jetzt im Menue Bearbeiten (nach "Alles markieren", durch eine Trennlinie abgesetzt). "Naechstes Dokument" (Shortcut .) und "Vorheriges Dokument" (Shortcut ,) stehen im Menue Ansicht zwischen "Alles ausklappen" und "Syntax-Sprache". Menue-IDs, Shortcuts und `main.c` sind unveraendert (die Eintraege werden ueber `MUIA_UserData` gefunden).

### Einstellungsfenster: Breite, Schliessen, Vordergrund

- Die Seitenliste links hat jetzt genau die Breite des laengsten Eintrags (`MUIA_List_AdjustWidth`, Gewicht 0), die Seite rechts bekommt den Rest; das Fenster ist mit 860 Pixeln etwas breiter.
- Neuer Knopf "Schliessen" (zwischen "Speichern" und "Zuruecksetzen"), schliesst nur das Fenster, ohne zu speichern oder anzuwenden.
- "Anwenden" und "Speichern" bauen das Hauptfenster neu auf (Schliessen/Oeffnen), das dabei nach vorn kommt und das Einstellungsfenster verdeckte. `AvibePrefsToFront()` holt es nach jeder Aktion wieder nach vorn und aktiviert es. Ein Klick auf das Hauptfenster bringt dieses weiterhin nach vorn (Intuition kennt kein "immer oben"); wer das ganz verhindern will, braucht ein modales Fenster, das das Hauptfenster waehrend der Einstellungen sperrt.

### Listen Fkt, Str und Sym

Die drei Reiter im rechten Seitenbereich (vorher Platzhalter) sind Listen (`NListview`) des aktiven Dokuments; ein Doppelklick springt im Editor zur Fundstelle (Cursor auf Zeile und Spalte, Tastatur zurueck in den Editor, eingeklappte Bloecke werden dafuer aufgeklappt).

- **Fkt**: C/C++ Funktionsdefinitionen (auch Makrofunktionen wie `DISPATCHER(Name)`, `extern "C" { }`), AmigaShell `lab`/`label`, ARexx `name:`, Make-Ziele, Assembler-Marken, Lua `function`, Python `def`/`class`. **Str**: Zeichenketten (ohne Anfuehrungszeichen). **Sym**: `#define`, `struct`/`union`/`enum`/`class`-Namen, `typedef`-Namen, Make-Variablen, Shell `alias`/`set`/`setenv`, Assembler `equ`/`macro`, Lua-Zuweisungen am Zeilenanfang. Jede Zeile zeigt Name und `(Zeilennummer)`, die Liste folgt der Reihenfolge im Text; unter den Reitern steht eine Zusammenfassung ("12 Fkt, 40 Str, 7 Sym").
- Bibliothek (API 1.2, Bibliothek 1.2): neue Funktion `ScanSymbols` im Interface `main` (`library/src/avibe_symbols.c`, Beschreibung in `library/include/avibe_symbols.h`). Sie baut auf dem Tokenizer auf (Kommentare und Zeichenketten sind damit erkannt), arbeitet zeilenweise und liefert hoechstens `max` Eintraege; die Rueckgabe ist die Gesamtzahl der Fundstellen. Bei C werden Klammertiefe, `typedef`, `struct`-Namen, Praeprozessor-Fortsetzungszeilen und `extern "C"` mitgefuehrt; eine Funktion ist ein Name vor `(` auf Ebene 0, wenn danach `{` folgt (Prototypen und Zuweisungen zaehlen nicht).
- App: neues Modul `src/avibe_symlist.c`/`inc/avibe_symlist.h`. Gelesen wird erst nach 0,8 s Ruhe nach einer Textaenderung, beim Wechsel von Dokument oder Sprache sofort. Aenderungen erkennt `AvibeSyntaxPoll()` und zaehlt dazu `doc->textRevision` (global eindeutig, `AvibeDocumentNextRevision()`). Grenzen: 5000 Eintraege je Dokument (dann "Liste gekuerzt"), keine Listen ab 150000 Zeilen. Ohne Syntax-Sprache (Text) oder mit einer Bibliothek aelter als 1.2 bleiben die Listen leer und die Zusammenfassung sagt warum. Doppelklick-IDs 330..332.
- Tests auf dem Entwicklungsrechner: `tests/symbols_test.c` (eingebaute Pruefungen fuer alle Sprachen, Grenzfaelle und lange Namen; mit Dateinamen als Argument gibt es die Fundliste einer Datei aus; Aufruf steht im Kopf der Datei) und ein Zufallstest mit ASan/UBSan ohne Befund.
- Nicht gebaut/getestet auf dem Amiga (Bibliothek und App); die Oberflaeche wurde nur auf Syntaxfehler geprueft.

### Projektbaum und Seite "Development"

Der linke Seitenbereich (vorher Platzhalter) ist jetzt der Projektbaum. Ein Projekt ist ein Ordner auf der Platte; zusaetzlich kann im Ordner eine Projektdatei `Avibe.project` liegen.

- **Anzeige:** Wurzel ist der Projektname (aus `Avibe.project`, sonst der Ordnername), darunter Unterordner und Dateien: Ordner zuerst, dann alphabetisch ohne Beachtung der Gross-/Kleinschreibung; `*.info` (Icons), `*.o` und `*.d` (Build-Zwischendateien) und Links werden nicht gezeigt. Hoechstens 4000 Eintraege und 8 Ebenen (danach steht "... (Liste gekuerzt)"). Doppelklick auf eine Datei oeffnet sie im Editor (`AvibeWorkspaceOpenPath`, wie bei der Trefferliste); Ordner oeffnet/schliesst der Baum selbst (Ordner sind anfangs zugeklappt).
- **Menue Projekt:** "Projekt oeffnen..." (Ordnerdialog, Menue-ID 46), "Projekt schliessen" (47), "Projektbaum aktualisieren" (48); "Neues Projekt..." (49) startet den Projektassistenten (siehe unten). Der Projektordner steht in `ENVARC:AvibeCoder.prefs` (`projectdir`, wird beim Beenden gesichert wie der letzte Dateiordner) und wird beim Start wieder geoeffnet.
- **Seite "Development":** Projektordner (Ordnerwahl), Projektname, Make-Befehl. "Anwenden": ein anderer Ordner wird geoeffnet (Name und Befehl kommen dann aus dessen `Avibe.project`), ein leerer Ordner schliesst das Projekt, sonst werden Name und Befehl in `Avibe.project` geschrieben (nur bei Aenderung). "Zuruecksetzen" leert die drei Felder.
- **Projektdatei:** Textdatei mit `name=...` und `make=...` (weitere Zeilen werden ignoriert). Der Make-Befehl wird noch nicht ausgefuehrt; er ist fuer den spaeteren Build vorgesehen.
- **Technik:** `src/avibe_project.c`/`inc/avibe_project.h` (Ordner lesen mit `ObtainDirContext`/`ExamineDir`, Baum fuellen mit `MUIM_NListtree_Insert`, Knoten merkt sich `project->nodes`, `tn_User` bleibt 0, weil der String-Konstruktor/-Destruktor des Baums den User-Wert als Zeiger behandelt; Namen kopiert der Baum selbst, `MUIV_NListtree_ConstructHook_String`; Ordner stehen blau und fett, Makro `AVIBE_FOLDER_STYLE`). Die reinen Teile (Projektdatei lesen/schreiben, Sortierung, Pfade zusammensetzen, Ausblendregel) stehen in `src/avibe_projectfile.c` und sind auf dem Linux-Rechner getestet: `tests/projectfile_test.c` (Aufruf im Kopf der Datei).
- Nicht gebaut/getestet auf dem Amiga. Die NListtree-Aufrufe (`MUIM_NListtree_Insert`, `_Clear`, `MUIA_NListtree_Active`, `MUIA_NListtree_DoubleClick`) konnten hier mangels Header nicht einmal auf Syntax geprueft werden; bei einem Uebersetzungsfehler bitte die Meldung schicken.

## Mehrsprachigkeit (Branch `mehrsprachig`)

Alle Texte der Oberflaeche kommen aus AmigaOS-Katalogen (locale.library). Eingebaut ist **Englisch**; ein deutscher Katalog liegt bei. Welche Sprache gilt, bestimmt die Locale-Einstellung des Systems.

- `catalogs/avibe.cd`: Beschreibung (Name, Nummer, englischer Text), Format wie bei FlexCat.
- `catalogs/deutsch.ct`: deutsche Uebersetzung (mit echten Umlauten, Latin-1 im Katalog).
- `inc/avibe_msg.h` und `src/avibe_msg.c`: **erzeugt** (`make catalogs` oder `python3 tools/catalog.py`) und mit eingecheckt, damit der Bau auf dem Amiga/Debian kein Python braucht. Nicht von Hand aendern.
- `dist/Catalogs/german/avibe.catalog` (Sprachname in der Datei: deutsch; auch `deutsch/`, gleicher Inhalt, falls das System die Sprache so nennt): der fertige Katalog (IFF `FORM CTLG`), ohne FlexCat erzeugt. Alternativ: `FlexCat catalogs/avibe.cd catalogs/deutsch.ct CATALOG dist/Catalogs/german/avibe.catalog`.
- Der Sprachname ist der des Systems (Locale-Einstellung, bei dir `german`; `AvibeLanguage` in ENV: erzwingt eine Sprache zum Testen). Der Katalog wird in `PROGDIR:Catalogs/<Sprache>/avibe.catalog` oder `LOCALE:Catalogs/<Sprache>/avibe.catalog` gesucht. `make release` legt `Catalogs/` neben das Programm.
- Im Code: `MSG(MSG_NAME)` (`avibe_locale.h`). Texte in statischen Feldern werden zur Laufzeit gefuellt (Einstellungen, Tabtitel, Suchfenster, Assistent).
- Neue Sprache: `catalogs/<sprache>.ct` aus `german.ct` kopieren (`## language <sprache>`), uebersetzen, `make catalogs`. Pruefung der Platzhalter: `python3 tests/catalog_check.py`.
- Neuer Text: Eintrag mit neuer Nummer an `avibe.cd` haengen (Nummern nie wiederverwenden), in allen `.ct` ergaenzen.
- Nicht uebersetzt: Dev-Logs, Inhalt der erzeugten Projektdateien (Makefile-Kommentare, Vorlagenquelltexte) und die Dateien `Avibe.project`/`Avibe-Import.log`-Schluessel. Das Import-Log wird in der Sprache des Katalogs geschrieben.
- Ungeprueft auf dem Amiga (nur Katalog-Format und Hostteile wurden hier getestet).

## Werkzeugleiste (Branch `v1-0-oberflaeche`)

Ueber dem Editor liegt eine Werkzeugleiste mit `TheBar.mcc` und `TheBarVirt.mcc` (Paket MCC_TheBar, OS4Depot; beide Klassen werden beim Start geprueft). Die Leiste steckt in einer Scrollgroup und bleibt bei schmalem Fenster scrollbar. Gruppen: Datei (Neu, Oeffnen, Speichern, Alle speichern), Bearbeiten (Rueckgaengig, Wiederholen, Ausschneiden, Kopieren, Einfuegen), Suchen (Suchen und Ersetzen, Im Projekt suchen), Bauen (Bauen, Starten, Aufraeumen, Stopp).

- `src/avibe_toolbar.c/.h`: Schaltflaechen; jede meldet denselben Auftrag wie der Menuepunkt (`AVIBE_MENU_...` per `MUIM_TheBar_Notify` und `MUIM_Application_ReturnID`), die Hauptschleife aendert sich nicht.
- Symbole: eigene einfache 24x24-Bilder, als PNG-Streifen (15 Symbole in einer Zeile) ins Programm eingebettet (`src/avibe_toolbar_png.c`). Beim Start schreibt das Programm ihn nach `T:avibe_toolbar.png` (TheBar laedt ihn ueber die Datatypes: `MUIA_TheBar_PicsDrawer`/`MUIA_TheBar_Strip`) und loescht ihn beim Beenden wieder (`AvibeToolbarCleanup`). Liegt `PROGDIR:Pics/avibe.png` neben dem Programm, wird stattdessen diese benutzt: so lassen sich die Symbole austauschen (Reihenfolge: Neu, Oeffnen, Speichern, Alle speichern, Rueckgaengig, Wiederholen, Ausschneiden, Kopieren, Einfuegen, Suchen, Im Projekt suchen, Bauen, Starten, Aufraeumen, Stopp; je 24 Pixel breit). Erzeugt mit `python3 tools/icons.py` (`dist/Pics/avibe.png`, Vorschau `tools/icons_preview.png`). Eingebaute ARGB-Brushes (`MUIA_TheBar_Images`) zeigten Streifen und wurden verworfen.
- Tooltip = Menuetext (kommt aus dem Katalog, also auch deutsch).
- Hinweis: Die Schaltflaechen sind immer aktiv; ein Klick ohne passenden Zustand (z. B. Rueckgaengig ohne Aenderung) tut nichts.

## Fenster und Teiler

Das Hauptfenster oeffnet auf der ganzen Flaeche des Workbench-Bildschirms (unter der Titelleiste), `AvibeFitWindowToScreen`. Eine gemerkte Groesse (Einstellungen > Allgemein) bleibt gueltig und wird nur zurechtgerueckt, wenn sie nicht mehr auf den Bildschirm passt. Zwischen Projektbaum, Editor, Informationen und zwischen Editor und Ausgabe sitzen verschiebbare Teiler (`BalanceObject`). Die Rahmentitel der vier Bereiche entfallen.

## Version 1.0

**Auslieferung bauen:** `make prod` baut zuerst `AvibeEditor.mcc` und `avibe.library` (`make libs`), dann das Programm ohne Logdatei und legt alles in `build/Avibe_Coder_<Version>/` ab (Programm, `AvibeEditor.mcc`, `avibe.library`, `LIESMICH.txt`, `COPYING`, `Catalogs`, `Help`) plus `.lha` oder `.zip`. Der Ordner `Pics` entfaellt: die Toolbar-Symbole stecken im Programm (`dist/Pics/avibe.png` bleibt als Quelle und optionaler Ersatz). `make release` macht dasselbe mit Logdatei (Testversion, `release/`). Nicht auf dem Amiga getestet.

Aktuelle Programmversion 1.0 (`AVIBE_VERSION_MAJOR/MINOR` in `inc/avibe_version.h`, Datum 03.11.2026). `avibe.library` meldet ebenfalls 1.0 (03.11.2026; `library/src/avibe.library_rev.h`, `avibe_version.c`; die API-Version in `avibe_lib_version.h` ist davon unabhaengig und bleibt 1.2), `AvibeEditor.mcc` 1.0 (`editor_mcc/mcc/version.h`, Datum 03.11.2026). `make release` erzeugt `release/Avibe_Coder_1.0`. Vor dem Veroeffentlichen noch offen: Merge nach main und Tag.

## Version 0.9

Aktuelle Programmversion 0.9 (`AVIBE_VERSION_MAJOR/MINOR` in `inc/avibe_version.h`, Datum 31.10.2026): Mehrsprachigkeit ueber AmigaOS-Kataloge (siehe Abschnitt "Mehrsprachigkeit"). Englisch ist eingebaut, Deutsch liegt als Katalog bei (`Catalogs/german/avibe.catalog`, auch unter `deutsch/`). `make release` erzeugt `release/Avibe_Coder_0.9` mit `Catalogs/`.

## Version 0.8

Aktuelle Programmversion 0.8 (`AVIBE_VERSION_MAJOR/MINOR` in `inc/avibe_version.h`, Datum 31.10.2026): Schoenheitsfehler. Neu sind die waagerechte Scrollleiste im Editor (`MUIA_AvibeEditor_HorizontalSlider`, `MUIA_Group_Horiz` fuer die Leiste), die Statuslampe `Lamp.mcc` (optional; gruen im Leerlauf, rot bei laufendem Befehl; `AvibeUiSetStatusBusy`) und das Kontextmenue im Projektbaum (Rechtsklick; `AvibeProjectCreateContextMenu`). Der Linienstil des Baums laesst sich nur in den MUI-Einstellungen von NListtree waehlen. `make release` erzeugt `release/Avibe_Coder_0.8`.

## Version 0.7

Aktuelle Programmversion 0.7 (`AVIBE_VERSION_MAJOR/MINOR` in `inc/avibe_version.h`, Datum 31.10.2026): neu sind "Ordner importieren..." (siehe Abschnitt "Ordner importieren"), die Suche im ganzen Projekt (Bereich `Projektordner`, Menue Bearbeiten > Im Projekt suchen...) und die Dateioperationen im Projektbaum (Menue Projekt: Neue Datei, Neuer Ordner, Umbenennen, Loeschen). Behoben: der Bau ohne `-DAVIBE_DEV` scheiterte beim Linken an `AvibeLog`. `make release` erzeugt `release/Avibe_Coder_0.7`.

## Version 0.6

Aktuelle Programmversion 0.6 (`AVIBE_VERSION_MAJOR/MINOR` in `inc/avibe_version.h`, Datum 28.10.2026): neu sind "Starten" (Menue Projekt > Starten, Taste R, Knopf im Reiter Build: fuehrt das gebaute Programm aus, Ausgabe im Reiter Build) und die Compiler- und SDK-Konfiguration (Einstellungen > Development: Compiler, Standardoptionen, Include-/Bibliotheksordner, "SDK erkennen"; pro Projekt mit `compiler=`/`stdflags=` in `Avibe.project` ueberschreibbar). `make release` erzeugt `release/Avibe_Coder_0.6`.

### Version 0.5 (Stand davor)

Aktuelle Programmversion 0.5 (`AVIBE_VERSION_MAJOR/MINOR` in `inc/avibe_version.h`, Datum 28.10.2026): neu sind der Projektbaum, der Projektassistent ("Neues Projekt..." mit Vorlagen und erzeugtem Makefile), der Build ("Bauen"/"Aufraeumen" mit Reiter Build) und die Fehler-/Warnungsliste im Reiter Debugging Infos (Doppelklick springt zur Stelle). Der Projektbaum blendet `*.info`, `*.o` und `*.d` aus. `make release` erzeugt `release/Avibe_Coder_0.5`.

### Version 0.4 (Stand davor)

Aktuelle Programmversion 0.4 (`AVIBE_VERSION_MAJOR/MINOR` in `inc/avibe_version.h`, Datum 22.10.2026): neu sind die Listen Fkt, Str und Sym (`avibe.library` 1.2, `ScanSymbols`); sonst wie 0.3. `make release` erzeugt `release/Avibe_Coder_0.4` mit Programm, `AvibeEditor.mcc`, `avibe.library`, `LIESMICH.txt` und `COPYING`.

### Version 0.3 (Stand davor)

Programmversion 0.3: Syntax-Hervorhebung mit `avibe.library` 1.1, Einstellungsfenster (Allgemein, Editor, Shell, Syntax), eigener Editor mit eigener Konfiguration, Sicherungen und automatisches Sichern, aufgeraeumte Menues.

### Projektassistent (Menue Projekt > "Neues Projekt...")

Fenster mit Projektname, Ordner ("Anlegen in") und Vorlage. Im gewaehlten Ordner entsteht ein Ordner mit dem Projektnamen (Zeichen wie `:` `/` `"` `#` `?` `*` entfallen) mit `src/`, `inc/`, `Avibe.project`, den Quelldateien der Vorlage und einem erzeugten `Makefile`. Danach wird das Projekt im Baum geoeffnet. Vorhandene Dateien werden nie ueberschrieben; gibt es im Ordner schon eine `Avibe.project`, wird abgelehnt.

- **Vorlagen:** Leeres Projekt (nur Ordner und Projektdatei); C-Programm (Shell) mit `src/main.c`; MUI-Anwendung (Fenster mit Text und Beenden-Knopf); Bibliothek (statisch: `src/<ziel>.c`, `inc/<ziel>.h`, Ergebnis `lib<ziel>.a`). **AmigaOS-Bibliothek (.library)** (Typ `amilib`): ein ladbares `<ziel>.library` mit Interface "main", aufgebaut wie `avibe.library` (ROMTag, Manager-Interface, Vektortabelle). Dateien: `src/init.c` (Open/Close/Expunge/Init, ROMTag), `src/<ziel>_main.c` (Funktionen, als Beispiel `Add` und `GetVersion`), `inc/<ziel>_rev.h` (Version), `inc/<ziel>_lib.h` (`struct <Ziel>IFace`, mit Benutzungsbeispiel im Kopf), `inc/<ziel>_vectors.h` (Vektortabelle, nur von `init.c` eingebunden). Eine neue Funktion kommt in `_main.c`, in `<Ziel>IFace` und an gleicher Stelle in `main_vectors`. Das erzeugte Makefile baut mit `-nostartfiles` und `-fno-tree-loop-distribute-patterns` (die Bibliothek hat kein libc) zu `<ziel>.library`; "Starten" gibt es dafuer nicht. Installieren: nach `LIBS:` kopieren und `Avail FLUSH`. Hinweis: die Vorlage ist aus `avibe.library` abgeleitet, nicht auf dem Amiga gebaut; ein Proto-/Inline-Header fuer Clients wird nicht erzeugt (Aufruf ueber `GetInterface`, siehe Kopf von `<ziel>_lib.h`). Aufruf einer Funktion im Client: `iface->Add(2, 3)` und `iface->GetVersion()`, **ohne** den Interface-Zeiger als erstes Argument (der AmigaOS-4-Compiler setzt `Self` beim Aufruf ueber ein Interface selbst ein, wie bei `IDOS->Open(...)`); die Implementierung in `<ziel>_main.c` nimmt `Self` dagegen als erstes Argument. Ohne `#define __USE_INLINE__` aufrufen, sonst wird `IExec->OpenLibrary` zu `IExec->IExec->OpenLibrary`.
- **Projektdatei:** neue Schluessel `type=leer|shell|mui|lib`, `target=` (Programmname, aus dem Ordnernamen), `cflags=`, `ldflags=`. Der Make-Befehl ist `make`. Die Einstellungsseite "Development" aendert nur Name und Make-Befehl; die anderen Schluessel bleiben erhalten.
- **Makefile:** erste Zeile `AUTOMATISCH ERZEUGT ...`. Es listet alle `src/*.c` (sortiert), nutzt `gcc` (nativ), `-Wall -Wextra -O2 -Iinc -MMD -MP` plus `cflags`/`ldflags` (MUI-Projekte zusaetzlich `-lauto`) und bindet optional `Makefile.user` ein (eigene Variablen und Regeln). `make clean` loescht mit `Delete` (Variablen `RM`/`RMFLAGS`; wer `rm` hat, setzt in `Makefile.user` `RM := rm -f` und `RMFLAGS :=`). "Projektbaum aktualisieren" schreibt es neu, damit neue Quelldateien dabei sind. Ein Makefile ohne die Kennzeile wird nie angefasst (von Hand gepflegt: erste Zeile loeschen).
- **Technik:** `src/avibe_projectgen.c` (reine Textfunktionen, getestet: `tests/projectgen_test.c`, Aufruf im Kopf; mit Ausgabeordner als Argument schreibt der Test die Vorlagen zum Uebersetzen), `src/avibe_wizard.c` (Fenster, Anlegen), `AvibeProjectWriteMakefile` in `src/avibe_project.c`. ReturnIDs 350/351.
- **Noch offen:** SDK-Erkennung und freie Compilerwahl (Stufe 3); heute immer `gcc`.

### Suchpfad der eingebauten Shell

Die Befehle der Shell laufen in eigenen Prozessen, die den Suchpfad der Amiga-Shell nicht erben (je nachdem, wie Avibe gestartet wurde, fand die Shell `make` nicht). Auf der Seite "Development" gibt es deshalb das Feld "Zusaetzliche Pfade" (Schluessel `shellpath` in `ENVARC:AvibeCoder.prefs`; Verzeichnisse durch Komma getrennt, z. B. `SDK:C, SDK:gcc/bin`). Ist es gefuellt, schreibt die Shell pro Befehl ein kleines Skript `T:AvibeShell_...` mit `Path "..." ADD QUIET` und dem Befehl und fuehrt es mit `Execute` aus; das Skript wird nach dem Befehl geloescht. Leer = wie bisher.

### Compiler und Optionen pro Projekt (Einstellungen > Development > Gruppe "Projekt")

Neben Name und Make-Befehl gibt es dort die Felder "Compiler (Projekt)" und "Optionen (Projekt)". Sie stehen als `compiler=` und `stdflags=` in `Avibe.project` und ueberschreiben die globalen Werte (leer = global). "Anwenden" schreibt sie in die Projektdatei (`AvibeProjectSetInfo` bekommt dafuer eine `AvibeProjectInfo`, `AvibePrefsSetProjectInfo`/`AvibePrefsDevelopmentInfo` ebenso); wirksam beim naechsten "Bauen". Nicht auf dem Amiga getestet.

### Compiler und SDK (Einstellungen > Development > "Compiler und SDK")

Das vom Assistenten erzeugte Makefile benutzt nicht mehr fest `gcc -Wall -Wextra -O2`, sondern die Konfiguration aus den Einstellungen (`ENVARC:AvibeCoder.prefs`: `compiler`, `stdflags`, `sdkinclude`, `sdklib`; Standard `gcc` und `-Wall -Wextra -O2`). Leere Felder bedeuten diese Standardwerte. Ein Projekt ueberschreibt Compiler und Standardoptionen in `Avibe.project` mit `compiler=` und `stdflags=`; `cflags=`/`ldflags=` kommen weiter zusaetzlich dazu. Ein gesetzter Include-Ordner erscheint als `-I<ordner>` in `CFLAGS`, ein Bibliotheksordner als `-L<ordner>` in `LDFLAGS` (Pfade mit Leerzeichen in Anfuehrungszeichen). Die Aenderung wirkt beim naechsten "Bauen" (das erzeugte Makefile wird dabei neu geschrieben).

"SDK erkennen" prueft `SDK:` und sucht dort den Compiler (`gcc/bin/gcc`, `C/gcc`, `bin/gcc`), den Include-Ordner (`Include/include_h`, `local/newlib/include`, `include`) und den Bibliotheksordner (`local/newlib/lib`, `newlib/lib`, `lib`); der erste Treffer wird in die Felder eingetragen (nur Vorschlaege, aenderbar) und samt Compiler im Feld daneben angezeigt. Der native Compiler findet das SDK meist selbst, dann bleiben die Ordnerfelder besser leer. Technik: `src/avibe_toolchain.c` (reine Funktionen, `tests/toolchain_test.c`), `AvibeProjectWriteMakefile` holt die globalen Werte ueber `AvibePrefsToolchain()`. Nicht auf dem Amiga getestet; die Suchlisten sind Annahmen ueber das SDK-Layout.

### Programm starten (Menue Projekt > Starten, Taste R, Knopf "Starten" im Reiter "Build")

Startet das gebaute Programm des Projekts im Projektordner (`<Projektordner>/<Ziel>`, Ziel aus `target=` in `Avibe.project`, sonst aus dem Projektnamen, wie im erzeugten Makefile; Technik: `AvibeGenProgramPath` in `avibe_projectgen.c`, getestet in `tests/projectgen_test.c`). Es wird nicht automatisch gebaut: fehlt die Datei, erscheint ein Hinweis. Bibliotheks-Projekte (`type=lib`) haben nichts zum Starten. Der Lauf nutzt denselben Runner wie der Build (`AvibeBuildStartProgram`): Ausgabe und Fehlerausgabe des Programms stehen live im Reiter **Build**, "Stopp" bzw. Projekt > "Build/Programm abbrechen" sendet Ctrl-C (ein MUI-Programm sollte `SIGBREAKF_CTRL_C` abfragen und sich beenden; sonst hilft das Schliessen seines Fensters). Danach steht in der Zusammenfassung "Starten: beendet". Programme, die Eingaben lesen, bekommen `NIL:` als Eingabe. Nicht auf dem Amiga getestet.

### Build (Menue Projekt > Bauen / Aufraeumen / Build abbrechen, Reiter "Build")

Der Make-Befehl des Projekts (`make=` in `Avibe.project`, sonst `make`) laeuft im Projektordner; seine Ausgabe erscheint live im Reiter **Build** (der Reiter wird beim Start des Builds gewaehlt). "Bauen" (Tastenkuerzel `B`) sichert vorher alle offenen Dokumente (`AvibeWorkspaceSaveAll`) und erneuert bei vom Assistenten angelegten Projekten das Makefile. "Aufraeumen" ruft `<make> clean` auf. Im Reiter gibt es dieselben Funktionen als Knoepfe plus "Stopp" (Ctrl-C an den Befehl) und "Leeren".

- **Zeilen:** Fehler dunkelrot und fett, Warnungen dunkelorange, Hinweise ("note:") dunkelblau (NList-Steuerzeichen `ESC P[RRGGBB]`, Makros `AVIBE_BUILD_STYLE_*` oben in `src/avibe_build.c`). Die Zusammenfassung (Fehler- und Warnungszahl, Zahl der Ausgabezeilen) steht ueber der Liste im Reiter Debugging Infos; "FEHLER" erscheint, sobald eine Fehlerzeile erkannt wurde (auch Linker- und make-Fehler wie `undefined reference` und `make: ***`).
- **Debugging Infos:** Gibt es nach dem Lauf Fehler oder Warnungen, schaltet Avibe auf den Reiter **Debugging Infos**. Dort steht je Meldung eine Zeile "Fehler  src/main.c Zeile 43, Spalte 63:  Text" (Fehler rot und fett, Warnungen gelb; Linker- und make-Fehler ohne Ort stehen ohne Sprung dabei). Doppelklick springt in das Dokument an die Stelle. Der Reiter Build behaelt die vollstaendige Ausgabe.
- **Anklickbar:** Doppelklick auf eine Zeile `datei:zeile:spalte: ...` (Spalte optional; Amiga-Pfade mit Laufwerk gehen) oeffnet die Datei (relativ zum Projektordner) und setzt den Cursor.
- **Logdatei:** Jeder Lauf von "Bauen"/"Aufraeumen" schreibt die komplette Ausgabe (Befehl, Ordner, alle Zeilen ohne die Grenze der Anzeige, am Ende das Ergebnis) in `build.log` im Projektordner (`AVIBE_BUILD_LOGFILE`, wird bei jedem Lauf neu angelegt; "Starten" schreibt keins). Die Datei laesst sich bei Fehlerberichten anhaengen; sie erscheint nach "Projektbaum aktualisieren" im Baum. Technik: `OpenBuildLog`/`WriteBuildLog`/`CloseBuildLog` in `avibe_build.c`.
- **Grenzen:** hoechstens 4000 Zeilen (danach "... Ausgabe gekuerzt") und 1000 anspringbare Stellen je Lauf. Ein Lauf zur Zeit.
- **Technik:** `src/avibe_runner.c` fuehrt den Befehl asynchron aus (wie die Shell: Hilfsprozess, `SystemTags` mit `PIPE:` als Ausgabe, zusaetzliche Suchpfade aus Einstellungen > Development ueber ein `Path ... ADD`-Skript), `src/avibe_build.c` ist der Reiter, `src/avibe_buildparse.c` wertet Zeilen aus (reine Funktionen, getestet: `tests/buildparse_test.c`). Der Terminal-Reiter (`avibe_shell.c`) und "Starten" benutzen denselben Runner.

## Editor-Komfort (Entwicklung zu 1.0)

- **Gehe zu Zeile:** Strg-G im Editor oder Bearbeiten > "Gehe zu Zeile..." (Amiga-G). Kleines Fenster `avibe_gotowin.c` (ReturnIDs 380/381), die Zahl wird auf den Zeilenbereich begrenzt (ARexx-Befehl `GOTOLINE` des Editors).
- **Weitersuchen:** F3 / Umschalt-F3 im Editor, auch als Menueeintraege. Suchtext: zuletzt benutzter, sonst der aus dem Suchfenster, sonst das Wort am Cursor. Am Dateiende bzw. -anfang wird umgebrochen. "Wort unter dem Cursor suchen" (Amiga-E) merkt sich das Wort fuer F3. Gross-/Kleinschreibung folgt dem Haken im Suchfenster.
- **Einruecken:** Tab bei einer Auswahl ueber mehrere Zeilen rueckt jede Zeile um einen Tabulator ein, Umschalt-Tab (oder Amiga-[ / Amiga-]) rueckt aus (ein Tab oder bis zu 4 Leerzeichen). Die Auswahl bleibt erhalten. Leere Zeilen bleiben leer.
- **Auskommentieren:** Amiga-/ schaltet die Zeilen der Auswahl (ohne Auswahl die Cursorzeile) um: `//` (C/C++), `;` (AmigaShell, Assembler), `#` (Makefile, Python), `--` (Lua). Sind alle nichtleeren Zeilen schon kommentiert, werden die Zeichen entfernt. ARexx und Text haben kein Zeilenkommentar-Zeichen (Hinweis).
- **Automatisches Einruecken:** Return uebernimmt die Einrueckung (Leerzeichen/Tabs) der vorigen Zeile (`MUIA_AvibeEditor_AutoIndent`, eingeschaltet in `AvibeEditorCreate`).
- **Klammerpaar:** Steht der Cursor auf oder direkt hinter ( ) [ ] { }, werden beide Klammern eingerahmt (`MUIM_AvibeEditor_MatchBracket`, gezeichnet in `PrintLine`; die Hauptschleife ruft sie bei geaenderter Cursorposition). Amiga-K springt zur passenden Klammer. Gesucht wird bis zu 300000 Zeichen weit, Zeichenketten und Kommentare werden nicht ausgenommen.
- **Lesezeichen:** drei je Dokument, Menue Bearbeiten > Lesezeichen (Setzen/Anspringen) und die vorhandenen Editor-Tasten Rechte Amiga-Umschalt-1..3 (setzen) und Rechte Amiga-1..3 (anspringen). Keine Markierung im Rand.
- **Technik:** `src/avibe_editcmd.c` (Zeilenbearbeitung ueber oeffentliche Methoden: Text exportieren, Zeilen umbauen, Bereich markieren, loeschen, einfuegen; zwei Undo-Schritte), Aenderungen in `editor_mcc` (`Comfort.c`, Tasten in `HandleInput.c`: F3, Strg-G, Tab und Umschalt-Tab melden sich per `MUIM_Application_ReturnID` 9100..9104, siehe `AvibeEditor_mcc.h`). Der Test `tests/editcmd_test.c` prueft die Zeilenumbauten mit einem Editor-Ersatz (Aufruf im Kopf). **Wichtig:** `AvibeEditor.mcc` muss neu gebaut und installiert werden (`make -C editor_mcc/mcc`), sonst fehlen Klammerrahmen, Auto-Einruecken und die Tasten. Nicht auf dem Amiga getestet.

## Zuletzt geöffnet, Drag & Drop, Projekteinstellungen (Entwicklung zu 1.0)

- **Zuletzt geöffnet:** Datei > "Zuletzt geöffnete Dateien" und "Zuletzt geöffnete Projekte", je 10 Einträge, neueste zuerst. Gespeichert in `ENVARC:AvibeCoder.recent` (Zeilen `F|Pfad` und `P|Pfad`). Dateien werden beim Öffnen über Dialog, Projektbaum, Menü oder Drag & Drop eingetragen (nicht beim stillen Wiederherstellen der Sitzung), Projekte in `AvibeProjectOpen`. Die Menütitel werden in der Hauptschleife nur bei Änderung nachgeführt; lange Pfade sind vorne mit `...` gekürzt. Technik: `src/avibe_recent.c`, Test `tests/recent_test.c` (Listen- und Kürzungsfunktion).
- **Drag & Drop:** Dateien und Ordner aus der Workbench auf das Hauptfenster ziehen. Das Fenster ist ein AppWindow (`MUIA_Window_AppWindow`); `MUIA_AppMessage` ruft einen Hook, der die Pfade (`NameFromLock` + `AddPart`) in eine Warteschlange legt und `AVIBE_ID_DROP` (384) meldet. Dateien öffnen sich in Reitern, ein Ordner wird als Projekt geöffnet. Technik: `src/avibe_drop.c`.
- **Projekteinstellungen:** Projekt > "Projekteinstellungen..." öffnet ein Fenster mit Name, Zielname, Make-Befehl, Compiler, Standard-, Compiler- (CFLAGS) und Linker-Optionen (LDFLAGS) des offenen Projekts; OK schreibt `Avibe.project` (`AvibeProjectSetFullInfo`). Leere Felder nutzen die globalen Einstellungen. Typ sowie Include-/Exclude-Listen importierter Projekte bleiben unverändert. Bei Assistenten-Projekten entsteht das Makefile beim nächsten Bauen neu. Technik: `src/avibe_projset.c` (ReturnIDs 382/383).
- Alles nicht auf dem Amiga getestet.

## Nachschlagen, Vervollständigen, Debug-Hilfe, Oberfläche (Entwicklung zu 1.0)

- **Definition nachschlagen** (Bearbeiten, Amiga-D): Name unter dem Cursor in Projekt und SDK-Headern suchen und die Datei an der Stelle öffnen; weitere Aufrufe schalten zum nächsten Treffer. Gelesen werden `#define`, `struct`/`union`/`enum`, `typedef`, Funktionen, Prototypen und Interface-Methoden `(*Name)(` (`src/avibe_defindex.c`, reine Funktionen, Test `tests/defindex_test.c` unter ASan/UBSan). Das Projekt wird bei jedem Aufruf neu gelesen, das SDK einmal (beim ersten Gebrauch, `src/avibe_lookup.c`). Ordner: Einstellungen > Development (Include-Ordner), `SDK:Include/include_h`, `SDK:local/newlib/include`, `SDK:include`. Die Erkennung ist eine Heuristik (Zeile für Zeile, Kommentare und Zeichenketten ausgenommen); Makros, die wie Funktionen aussehen, werden als Makro gefunden.
- **AutoDoc anzeigen** (Amiga-H): sucht den Eintrag (Kopfzeile `lib/Name  lib/Name` in `*.doc`) in `SDK:Documentation/AutoDocs` und Verwandten oder `ENV:AvibeAutodocDir` und zeigt den Text in einem Fenster (bis zum Seitenvorschub).
- **Vervollständigen** (Strg-Leertaste, auch im Menü): Wörter der offenen Dokumente (ab prefix+1 Zeichen), Namen aus Projekt und SDK. Ein Vorschlag wird eingesetzt, bei mehreren der gemeinsame Anfang und eine Liste (Doppelklick fügt ein).
- **Debuggen:** Projekt > "Mit gdb debuggen" startet `gdb -batch -ex run -ex bt -ex "info registers" --args <Programm>` im Reiter Build (Debugger-Name über `ENV:AvibeGdb`). Der Build-Parser erkennt jetzt auch `... at datei.c:42` und `datei.c:42` in beliebigen Logzeilen (Hinweis-Zeilen, per Doppelklick anspringbar; `tests/buildparse_test.c`). Projekt > "Absturz-/Enforcer-Log laden..." lädt eine Log-Datei in den Reiter Build. Eine interaktive gdb-Sitzung ist im Terminal nicht möglich, weil dessen Eingabe `NIL:` ist; Adressen ohne Quelltext-Zeile müssen mit gdb/addr2line aufgelöst werden.
- **Werkzeugleiste:** Symbole werden ausgegraut (`MUIM_TheBar_SetAttr`, `MUIV_TheBar_Attr_Disabled`): Sichern (Dokument geändert oder ohne Datei), Alles sichern, Rückgängig/Wiederholen, Ausschneiden/Kopieren (nur mit Markierung), Suchen im Projekt/Bauen/Starten/Aufräumen (nur mit Projekt, nicht während eines Laufs), Abbrechen (nur während eines Laufs).
- **Hilfe:** Hilfe > "Tastenkürzel..." (Textfenster, Katalogtext `MSG_SHORTCUTS_TEXT`, jetzt mit Editor-, Shell- und Dialogtasten) und "Hilfe (AmigaGuide)...", das `PROGDIR:Help/<sprache>/Avibe.guide` mit Multiview öffnet. Die Sprache folgt der Oberfläche (`AvibeLocaleIsGerman()`: Locale-Einstellung oder `ENV:AvibeLanguage`), fehlt die Datei, wird die andere Sprache genommen. Vier Guides in `dist/Help/deutsch/` und `dist/Help/english/` (ISO-8859-1): `Avibe.guide` (Kurzhilfe mit vollständiger Kürzelliste) und `User.guide` (vollständiges Benutzerhandbuch, 17 Kapitel); beide verweisen aufeinander. `make release` kopiert den Ordner `Help` mit. Prüfung: `python3 tests/guide_check.py` (Knoten, Links, Kürzel). Beim Testen mit `make dev` den Ordner `dist/Help` neben das Programm kopieren. Nicht auf dem Amiga getestet.
