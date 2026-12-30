# sensor_beide: eine Firmware für beide Sensoren

Firmware für den M5Stack NanoC6 (ESP32-C6), aufgebaut auf `../sensor`. Sie erkennt beim Start, welcher
Sensor angesteckt ist, und sendet nur dessen Werte. Alle Sensor-Nanos bekommen dieselbe Firmware.

| Sensor | `kind` | Messwerte |
|---|---|---|
| Grove AHT20 (Temperatur, Luftfeuchte) | `climate` | `aht_ok`, `temp_c`, `rh` |
| Grove Capacitive Moisture Sensor (Bodenfeuchte) | `soil` | `soil_mv`, `soil_pct` |
| keiner erkannt | `none` | keine, die Suche läuft weiter |

## Anschluss

**Beide Sensoren nur über ein Kabel mit 3,3-V-Regler anschließen.** Der Grove-Port des NanoC6 liefert 5 V.
Der AHT20 verträgt das zwar, seine Platine zieht aber SDA und SCL auf die Versorgungsspannung. Ohne Regler
liegen damit 5 V an G1 und G2, die nur für 3,3 V gemacht sind.

| Grove-Pin | AHT20 | Feuchtesensor |
|---|---|---|
| G1 | SCL | SIG |
| G2 | SDA | frei |
| VCC | 3,3 V hinter dem Regler | 3,3 V hinter dem Regler |
| GND | GND | GND |

- Nur **ein Sensor pro Nano**, denn beide brauchen G1.
- Für den AHT20 muss das Kabel G1 **und** G2 durchverbinden.
- Nicht auf Aderfarben verlassen, sie sind je nach Kabel verschieden.
- Den Feuchtesensor nur bis zur Markierung in Erde oder Wasser stecken, die Elektronik oben bleibt trocken.

Sensor wechseln: USB abziehen, Sensor tauschen, USB einstecken. Neu flashen ist nicht nötig.

## Flashen und Anzeigen

Braucht PlatformIO Core 6.2.0 oder neuer (mit 6.1.19 schlägt der Build fehl).

```bash
cd sensor_beide
pio run -t upload --upload-port /dev/ttyACM0
pio device monitor -p /dev/ttyACM0 -b 115200
```

Nach dem Umstecken kann der Port `/dev/ttyACM1` heißen. Vor dem Flashen die Anzeige mit `Strg+C` beenden.

## So funktioniert die Erkennung

1. Antwortet ein AHT20 auf I2C-Adresse `0x38`, ist es `climate`.
2. Sonst wird G1 einmal schwach nach unten und einmal nach oben gezogen. Ein angeschlossener Feuchtesensor hält
   den Wert fast fest (gemessen 1936 / 2172 mV), ein offener Pin folgt (1 / 3255 mV).
3. Der erkannte Typ bleibt bis zum Neustart. Fällt der AHT20 aus, kommt `aht_ok: false`.

## Kalibrierung der Bodenfeuchte

Hohe Spannung bedeutet trocken, niedrige nass. Oben in `src/main.cpp`:

```cpp
constexpr int kSoilMinMv = 1270; // nass    = 100 %, gemessen im Wasserglas
constexpr int kSoilMaxMv = 2083; // trocken =   0 %, gemessen an der Luft
```

`soil_pct = (Max - Messwert) / (Max - Min) * 100`, begrenzt auf 0 bis 100.

Das sind Startwerte aus Luft und Wasser. Für eine echte Pflanze beide ersetzen: Max in Erde messen, die gegossen
werden müsste, Min ein paar Minuten nach dem Gießen. Die Prozente sind ein Vergleichswert, kein Wassergehalt.

## Ausgabe

Eine JSON-Zeile pro Messung, über USB und per Thread an den Hub:

```json
{"id":"XXXXXXXX","seq":1,"kind":"soil","soil_mv":2089,"soil_pct":0,"cpu_c":55.6,"uptime_s":16, ...}
```

| Feld | Bedeutung |
|---|---|
| `id` | Feste Kennung des Nanos |
| `seq` | Laufende Nummer, beginnt nach jedem Start bei 1 |
| `kind` | Erkannter Sensor |
| `aht_ok` | AHT20 erfolgreich gelesen; sonst sind `temp_c` und `rh` `null` |
| `temp_c`, `rh` | Lufttemperatur in °C, relative Luftfeuchte in % |
| `soil_mv`, `soil_pct` | Bodenfeuchte als Spannung in mV und in % |
| `cpu_c`, `uptime_s`, `heap`, `reset` | Chiptemperatur, Laufzeit, freier Speicher, Grund des letzten Starts |
| `role`, `rloc16`, `parent`, `neighbors` | Rolle, Kurzadresse, Elternknoten und Nachbarn im Thread-Netz |
| `rssi`, `lqi_in`, `lqi_out` | Signalstärke in dBm, Verbindungsqualität 0 bis 3 |
| `tx_retry`, `tx_err` | Wiederholte und fehlgeschlagene Sendungen |

Ohne Hub ist der Nano selbst `Leader` und meldet etwa alle 2 Minuten `sensor_rejoin`. Das ist normal.

## Unterschiede zu `sensor`

- Sensorerkennung und die Felder `kind`, `soil_mv`, `soil_pct`
- `aht_ok`, `temp_c`, `rh` nur noch bei erkanntem AHT20
- Messung alle 5 s zum Testen statt alle 15 s (`kIntervalMs` in `src/main.cpp`). Vor dem Dauerbetrieb erhöhen,
  sonst füllt sich der Speicher des Hubs schneller.

## Stand 2026-12-30

Auf einem NanoC6 getestet:
- Feuchtesensor und AHT20 werden erkannt, auch nach dem Wechsel ohne neues Flashen
- Feuchtesensor: etwa 2083 mV an der Luft, 1270 mV im Wasser (mit einem Testprogramm gemessen)
- `soil_pct` an der Luft: 0 %

Noch nicht getestet:
- `soil_pct` im Wasser und in echter Erde
- Start ohne Sensor
- Übertragung zum Hub

Noch offen:
- `tools/view_logs.py` zeigt die Bodenfeuchte nicht an
- Die Kalibrierung gilt für alle Nanos gleich, eigene Werte pro Pflanze fehlen
