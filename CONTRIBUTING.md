# Regeln für dieses Repository

## Commits: Conventional Commits

```
<typ>(<optionaler bereich>): <kurze beschreibung im imperativ>
```

Typen: `feat`, `fix`, `docs`, `refactor`, `test`, `style`, `chore`. Ein Commit ist eine logische
Änderung; Sammel-Commits wie `update` oder `wip` vermeiden.

## Code

- C++17, Einrückung mit 4 Leerzeichen (siehe `.editorconfig`).
- Jede Datei, Klasse und öffentliche Methode bekommt einen Doxygen-Kommentar, wie bisher auf Deutsch.
- Kommentare erklären das Warum und nennen Einschränkungen.
- `tinyxml2` ist Fremdcode und wird nicht angepasst.
- Ändert sich Verhalten, werden [`docs/ALGORITHMEN.md`](docs/ALGORITHMEN.md) und die Liste der
  bekannten Grenzen mitgepflegt.

## Was nicht ins Repository gehört

- Videos und Aufnahmen von Personen
- Objektdateien und das gebaute Programm
- Zugangsdaten
- Fremdmaterial (Bilder, Audio, Schriften) ohne geklärte Lizenz

## Vor dem Push

- [ ] `make clean && make` läuft durch
- [ ] die betroffenen Modi wurden mit Kamera ausprobiert
- [ ] die Dokumentation passt zum Code
- [ ] `data/output/video2.avi` ist nicht versehentlich geändert
