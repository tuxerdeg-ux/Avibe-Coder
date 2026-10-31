"""Stellt in den ASCII-Umschreibungen der Quelltexte echte deutsche Umlaute (Latin-1) her.
Wortlisten-basiert: ein blindes ae->ae/oe/ue-Ersetzen waere falsch (z. B. 'Dateien', 'Quelle')."""
import re

STEMS = {
    'aender': 'änder', 'Aender': 'Änder', 'Aufraeum': 'Aufräum', 'Binaer': 'Binär',
    'Einfuegen': 'Einfügen', 'Faerbung': 'Färbung', 'oechstens': 'öchstens',
    'oeschen': 'öschen', 'geloescht': 'gelöscht', 'Naechst': 'Nächst', 'naechst': 'nächst',
    'Oeffnen': 'Öffnen', 'oeffnen': 'öffnen', 'geoeffnet': 'geöffnet',
    'Praeprozessor': 'Präprozessor', 'Pruef': 'Prüf', 'geprueft': 'geprüft',
    'Regulaer': 'Regulär', 'Rueckgaengig': 'Rückgängig', 'rueckgaengig': 'rückgängig',
    'Schluessel': 'Schlüssel', 'Ueber': 'Über', 'ueber': 'über', 'Ungueltig': 'Ungültig',
    'ungueltig': 'ungültig', 'Waehlen': 'Wählen', 'waehlen': 'wählen', 'gewaehlt': 'gewählt',
    'Zaehler': 'Zähler', 'Zuruecksetzen': 'Zurücksetzen', 'zurueckgenommen': 'zurückgenommen',
    'Zusaetzlich': 'Zusätzlich', 'aeltere': 'ältere', 'angehaengt': 'angehängt',
    'druecken': 'drücken', 'endgueltig': 'endgültig', 'fuer': 'für', 'Fuer': 'Für',
    'gehoeren': 'gehören', 'gehoert': 'gehört', 'gekuerzt': 'gekürzt', 'koennen': 'können',
    'laeuft': 'läuft', 'moeglich': 'möglich', 'verfuegbar': 'verfügbar', 'traegt': 'trägt',
    'groesse': 'größe', 'Gross': 'Groß', 'gross': 'groß', 'chliessen': 'chließen',
    'chliesst': 'chließt', 'maess': 'mäß', 'Hoechst': 'Höchst', 'hoechst': 'höchst',
    'Loesch': 'Lösch', 'loesch': 'lösch', 'Aenderung': 'Änderung',
}
_RX = re.compile('|'.join(sorted(map(re.escape, STEMS), key=len, reverse=True)))


def restore(s):
    return _RX.sub(lambda m: STEMS[m.group(0)], s)
