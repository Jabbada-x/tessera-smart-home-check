# Smart Home Check · v0.1.0

Read-only Tessera tile for up to 16 Home Assistant checks. Tap for details, tap again to cycle pages. Requires plugin API 0.32. No external services or scripts.

## Set up

Add the Home status tile and select one entity per check. Use only devices expected to be closed, locked or off.

## Einrichtung

In Tessera die Kachel Hausstatus ab 2×2 hinzufügen. Unter Prüfung 01 bis 16 einzelne Entitäten auswählen. Freie Felder bleiben unberücksichtigt. Jede Auswahl zählt einzeln. Für unterschiedliche Räume oder Szenarien mehrere Kacheln mit eigenen Auswahlen anlegen.

- Fenster, Türen und Garagentore als binary_sensor mit passender Geräteklasse sowie offene cover und entriegelte Schlösser erscheinen rot. Bei cover auch Rollläden nur auswählen, wenn geschlossen der Sollzustand ist.
- Feuchtigkeit, Rauch, Gas, CO und Probleme erscheinen bei on rot. Andere Binärsensoren, input_boolean, light und switch werden bei on als Hinweis gewertet. Nur Geräte auswählen, bei denen off erwünscht ist.
- Fehlende oder unbekannte Zustände verhindern die grüne Anzeige. Die Anzeige basiert auf den zuletzt von Tessera gelieferten Daten. Kein Ersatz für Alarmmeldungen oder eine Kontrolle vor Ort.
- Antippen öffnet alle Prüfungen. Bei mehreren Seiten durch Antippen weiterblättern. Zurück über die obere Leiste.

## Test

Zunächst ein Fenster, ein Licht und ein Schloss wählen. Zustände in Home Assistant ändern, die Sortierung prüfen und mit einem nicht verfügbaren Gerät testen. Anschließend auf 16 Felder erweitern. Die nutzbare Zahl hängt von der Größe der übertragenen Daten ab. Bei abgeschnittenen Daten weniger Felder je Kachel verwenden.

Run tests with `bash tests/run.sh`. Use the Tessera plugin tools check.py and preview.py on this directory for manifest validation and host rendering.
