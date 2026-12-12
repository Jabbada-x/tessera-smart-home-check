# Smart Home Check · v0.3.0

Tessera tile for up to 16 Home Assistant checks. Tap for details and tap the list to cycle pages. Requires plugin API 0.32.

## Set up

Add the Home status tile and select one entity per check. Use only devices expected to be closed, locked or off. Choose Home, Leaving home or Good night as the tile’s profile, or keep its custom name. Each tile has its own entity selection. The profile is shown on the tile and its detail view. Choose issues only, all checks or a summary. An optional script can be started from the details after a separate confirmation. The screen reports whether it sent the request. To display opening time, enable **Show opening duration** and select an entity with a valid `opened_at` attribute, as shown below.

## Einrichtung

In Tessera die Kachel Hausstatus ab 2×2 hinzufügen. Unter Prüfung 01 bis 16 einzelne Entitäten auswählen. Freie Felder bleiben unberücksichtigt. Jede Auswahl zählt einzeln. Unter Prüfprofil „Zuhause“, „Haus verlassen“ oder „Gute Nacht“ wählen. Für jedes Szenario eine eigene Kachel anlegen und die dort relevanten Entitäten auswählen. Das Profil erscheint in der Kachel und der Detailansicht. Mit „Kachelname verwenden“ bleiben vorhandene Kacheln unverändert benannt. Das Display wechselt Profile durch die Auswahl der jeweiligen Kachel.

- Fenster, Türen und Garagentore als binary_sensor mit passender Geräteklasse sowie offene cover und entriegelte Schlösser erscheinen rot. Bei cover auch Rollläden nur auswählen, wenn geschlossen der Sollzustand ist.
- Feuchtigkeit, Rauch, Gas, CO und Probleme erscheinen bei on rot. Andere Binärsensoren, input_boolean, light und switch werden bei on als Hinweis gewertet. Nur Geräte auswählen, bei denen off erwünscht ist.
- Fehlende oder unbekannte Zustände verhindern die grüne Anzeige. Die Detailansicht unterscheidet fehlende Daten, „Nicht verfügbar“, „Unbekannt“ und zu große Daten. Bei fehlenden oder unklaren Werten steht am Zähler zusätzlich ein Fragezeichen. Die Anzeige basiert auf den zuletzt von Tessera gelieferten Daten. Für Kontakte ohne regelmäßige Meldung gibt es keine pauschale Altersgrenze. Kein Ersatz für Alarmmeldungen oder eine Kontrolle vor Ort.
- Antippen öffnet alle Prüfungen. Bei mehreren Seiten durch Antippen weiterblättern. Zurück über die obere Leiste.

## Anzeige und Skript

Unter **Anzeige** zwischen „Nur Auffälligkeiten“, „Alle Prüfungen“ und „Nur Zusammenfassung“ wählen. Die Detailansicht zeigt in allen drei Fällen sämtliche Prüfungen.

Unter **HA-Skript (optional)** ein vorhandenes Skript auswählen, etwa ein Skript, das beim Verlassen des Hauses ausgewählte Lichter ausschaltet. In der Detailansicht **Skript ausführen** antippen, den Skriptnamen prüfen und mit **Ausführen** bestätigen. **Abbrechen** führt zur Detailansicht zurück. Das Display meldet, ob es den Aufruf gesendet hat. Ob das Skript erfolgreich lief, steht in Home Assistant.

## Öffnungsdauer

**Öffnungsdauer anzeigen** aktivieren. Bei offenen Kontakten mit einem gültigen Attribut `opened_at` zeigt das Display die verstrichene Zeit. Das Attribut kann ein ISO-Zeitstempel oder ein Unix-Zeitstempel in Sekunden sein. Fehlt es oder liegt es in der Zukunft, bleibt es bei der Statusanzeige. Ein Neustart oder der Übergang von „Nicht verfügbar“ zurück zu „Offen“ kann in Home Assistant den Zeitpunkt neu setzen, selbst wenn das Fenster in der Zwischenzeit offen blieb.

Für einen üblichen Fensterkontakt kann Home Assistant den letzten Zustandswechsel über einen Template-Binärsensor bereitstellen. In Tessera wird dieser Template-Sensor für die Prüfung ausgewählt. Die Quell-Entität in diesem Beispiel durch deine eigene ersetzen. Falls in `configuration.yaml` bereits ein `template:`-Block vorhanden ist, die Liste darunter ergänzen.

```yaml
template:
  - binary_sensor:
      - name: "Fenster Büro mit Öffnungsdauer"
        unique_id: tessera_office_window_duration
        device_class: window
        availability: "{{ has_value('binary_sensor.fenster_buero') }}"
        state: "{{ is_state('binary_sensor.fenster_buero', 'on') }}"
        attributes:
          opened_at: >-
            {{ as_timestamp(states.binary_sensor.fenster_buero.last_changed) | int
               if is_state('binary_sensor.fenster_buero', 'on') else none }}
```

[Template-Binärsensoren in Home Assistant](https://www.home-assistant.io/integrations/template/#binary-sensor)

## Test

Zunächst ein Fenster, ein Licht und ein Schloss wählen. Zustände in Home Assistant ändern, die Sortierung prüfen und mit einem nicht verfügbaren Gerät testen. Anschließend auf 16 Felder erweitern. Die nutzbare Zahl hängt von der Größe der übertragenen Daten ab. Bei abgeschnittenen Daten weniger Felder je Kachel verwenden.

Run tests with `bash tests/run.sh`. Use the Tessera plugin tools check.py and preview.py on this directory for manifest validation and host rendering.
