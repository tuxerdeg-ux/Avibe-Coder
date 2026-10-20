#!/usr/bin/env bash
# Git-Hilfe fuer das Projekt Avibe_Coder
# Keine Dateien loeschen, keine Aenderungen verwerfen und nichts automatisch hinzufuegen.

set -u
REPO_DIR="/mnt/samba/Amiga/Avibe_Coder"

if ! command -v git >/dev/null 2>&1; then
    echo "Fehler: git wurde nicht gefunden."
    exit 1
fi
if [[ ! -d "$REPO_DIR/.git" ]]; then
    echo "Fehler: Git-Repository nicht gefunden: $REPO_DIR"
    echo "Passe REPO_DIR im Skript an, falls dein Repository woanders liegt."
    exit 1
fi
cd "$REPO_DIR" || exit 1

pause() { echo; read -r -p "Weiter mit Enter..." _; }

show_status() {
    echo; echo "=== Git-Status ==="; git status; pause
}

pull_changes() {
    echo; echo "=== Status vor Pull ==="; git status --short
    echo; echo "Pull holt Commits von origin/main. Nicht committete Aenderungen koennen den Pull verhindern."
    read -r -p "Jetzt 'git pull --ff-only origin main' ausfuehren? (j/N): " answer
    if [[ "$answer" == "j" || "$answer" == "J" ]]; then git pull --ff-only origin main; else echo "Abgebrochen."; fi
    pause
}

show_diff() {
    echo; echo "=== Nicht vorgemerkte Aenderungen ==="; git diff --stat; git diff
    echo; echo "=== Vorgemerkte Aenderungen ==="; git diff --cached --stat; git diff --cached
    pause
}

stage_files() {
    echo; echo "=== Aktueller Status ==="; git status --short
    echo; echo "Gib die Pfade der Dateien einzeln ein, die in den Commit sollen."
    echo "Beispiel: src/main.c. Enter ohne Pfad beendet die Auswahl."
    while true; do
        read -r -p "Dateipfad (Enter zum Beenden): " path
        [[ -z "$path" ]] && break
        git add -- "$path" || echo "Konnte nicht vorgemerkt werden: $path"
    done
    echo; echo "=== Vorgemerkte Aenderungen ==="; git status --short; git diff --cached --stat
    echo "Pruefe die Inhalte vor dem Commit mit Menuepunkt 5 oder 3."
    pause
}

show_staged() {
    echo; echo "=== Vorgemerkte Aenderungen ==="; git status --short; git diff --cached
    pause
}

commit_changes() {
    echo; echo "=== Vorgemerkte Aenderungen ==="; git status --short; git diff --cached --stat
    if git diff --cached --quiet; then echo "Keine Aenderungen fuer einen Commit vorgemerkt."; pause; return; fi
    echo; git diff --cached --name-status
    read -r -p "Commit-Nachricht: " message
    if [[ -z "$message" ]]; then echo "Leere Commit-Nachricht; abgebrochen."; pause; return; fi
    echo; read -r -p "Commit mit dieser Nachricht erstellen? (j/N): " answer
    if [[ "$answer" == "j" || "$answer" == "J" ]]; then git commit -m "$message"; else echo "Abgebrochen."; fi
    pause
}

push_changes() {
    echo; echo "=== Status vor Push ==="; git status
    echo; echo "Push uebertraegt lokale Commits zu GitHub. Nicht committete Dateien werden nicht uebertragen."
    read -r -p "Jetzt 'git push origin main' ausfuehren? (j/N): " answer
    if [[ "$answer" == "j" || "$answer" == "J" ]]; then git push origin main; else echo "Abgebrochen."; fi
    pause
}

show_log() { echo; echo "=== Letzte 15 Commits ==="; git log -15 --oneline --decorate; pause; }

show_help() {
    cat <<'HELP'
Git-Kurzuebersicht

  git pull --ff-only origin main  Neue Commits von GitHub holen
  git status                     Zustand des Arbeitsverzeichnisses anzeigen
  git diff                       Nicht vorgemerkte Aenderungen ansehen
  git add DATEI                  Eine bestimmte Datei vormerken
  git diff --cached              Vorgemerkte Aenderungen kontrollieren
  git commit -m "Nachricht"      Vorgemerkte Aenderungen lokal sichern
  git push origin main            Lokale Commits zu GitHub uebertragen

Merke: pull = holen, add = vormerken, commit = lokal sichern, push = hochladen.

Dieses Skript verwendet kein 'git add .' und loescht oder verwirft keine Dateien.
Pull, Commit und Push erfordern eine ausdrueckliche Bestaetigung.
HELP
    pause
}

while true; do
    clear 2>/dev/null || true
    echo "======================================"
    echo " Git-Hilfe - Avibe_Coder"
    echo "======================================"
    echo "Repository: $REPO_DIR"
    echo
    echo "1) Git-Status anzeigen"
    echo "2) Aenderungen von GitHub holen (pull)"
    echo "3) Aenderungen anzeigen (diff)"
    echo "4) Dateien fuer Commit auswaehlen (add)"
    echo "5) Vorgemerkte Aenderungen anzeigen"
    echo "6) Commit erstellen"
    echo "7) Commits zu GitHub uebertragen (push)"
    echo "8) Letzte Commits anzeigen"
    echo "9) Git-Kurzhilfe"
    echo "0) Beenden"
    echo
    read -r -p "Auswahl: " choice
    case "$choice" in
        1) show_status ;;
        2) pull_changes ;;
        3) show_diff ;;
        4) stage_files ;;
        5) show_staged ;;
        6) commit_changes ;;
        7) push_changes ;;
        8) show_log ;;
        9) show_help ;;
        0) echo "Fertig."; exit 0 ;;
        *) echo "Ungueltige Auswahl."; pause ;;
    esac
done
