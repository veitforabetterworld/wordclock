# Wortuhr v2

11 × 11 Buchstaben im 20-mm-Raster, Gehäuse ca. 229 × 229 × 28 mm. Zeit per **DCF77**, LEDs sind
[WS2812B-Snap-Panels](https://github.com/veitforabetterworld/ws2812b-snap-panel).

![Wortuhr: ES IST DREI VOR DREIVIERTEL FÜNF](bilder/wortuhr.png)

*„ES IST DREI VOR DREIVIERTEL FÜNF“ (16:42). Das V zwischen ES und IST blinkt bis zum ersten DCF77-Empfang grün
im Sekundentakt (in Sekunde 59 Pause = guter Empfang).*

```sh
git clone --recurse-submodules https://github.com/veitforabetterworld/wordclock.git
```

## Teile

| Anzahl | Teil |
|---|---|
| 5 | Snap-Panel SMD (ab v2.1, 98,8 mm), bestellen siehe [Snap-Panel-README](https://github.com/veitforabetterworld/ws2812b-snap-panel) |
| 1 | Arduino Nano, ohne Stiftleisten |
| 1 | Pollin DCF-1 mit Ferritantenne |
| 1 | USB-C-Buchsenplatine (mit 5,1-kΩ-CC-Widerständen) + USB-C-Netzteil 5 V / 3 A |
| je 1 | LDR, 10 kΩ, 330 Ω |
| 242 | M2-Kunststoffschrauben 2,2 × 6,5 mm (2 je Zelle) |
| | Filament: schwarz (Front, z. B. ASA), transparent (PC), PETG oder PLA (Deckel) |

## 1. Drucken

STLs erzeugen (OpenSCAD ≥ 2025, Python):

```sh
python tools/kicad/pft.py stl            # front, front_klar, deckel nach build/stl/
```

Vorher in `gehaeuse/wordclock.scad` die Maße von DCF-1-Platine und Antenne nachmessen (`DCF_PCB`, `DCF_ANT`).

- **Front** (Bett ≥ 230 mm, AMS): `front.stl` (schwarz) und `front_klar.stl` (transparent) zusammen laden,
  „als ein Objekt mit mehreren Teilen laden?“ → **Ja**, Filamente zuweisen. Sichtseite unten, Schichthöhe 0,2 mm.
- **Deckel:** Außenseite unten, PETG oder PLA.
- Zum Ausprobieren: `gehaeuse/testbuchstabe.scad` ist eine einzelne Zelle mit Buchstabe.

## 2. LED-Panels aufteilen und löten

121 LEDs = 4 ganze Panels + 21 Zellen aus dem fünften:

```
           Spalte 1-5        Spalte 6-10       11
Reihe 1-5  [Panel A]         [Panel B]         Einzelzellen
Reihe 6-10 [Panel C, 180°]   [Panel D, 180°]   Einzelzellen
Reihe 11   [Streifen 1×5]    [Streifen 1×5]    Einzelzelle
```

- Panels C und D **um 180° gedreht** einbauen (Reihe 6 läuft dann nach links).
- Panel E: zwei Reihen als 1×5-Streifen abbrechen (Reihe 11), den Rest in Einzelzellen. Einzelzellen so drehen,
  dass der Datenpfeil zur Reihe passt (ungerade Reihen → rechts, gerade ← links).
- **Zickzack:** Innerhalb eines Stücks am Reihenende die **Lötbrücke** mit dem Pfeil zur nächsten Reihe zuzinnen
  (oben oder unten, nur am Reihenende). Zwischen getrennten Stücken `DO` → `DI` mit kurzem Draht.
- Panels der alten Version (100 mm) an den Stoßkanten zwischen zwei Stücken je 0,6 mm abschleifen.

| Verbindung | |
|---|---|
| Nano **D6** → 330 Ω → `DI` Reihe 1, Spalte 1 | Daten |
| `5V` / `GND` jedes Stücks → USB-C `VBUS` / `GND`, ebenso Nano `5V` / `GND` | Strom |
| DCF-1 `VDD` → Nano **3V3**, `GND` → GND, `PON` → GND, `T` → Nano **D2** | Funkuhr |
| LDR zwischen **A0** und GND, 10 kΩ von A0 nach 5V | Helligkeit |

## 3. Zusammenbau

1. Die Panels von hinten an die Schraubdome der Front schrauben (2 Schrauben je Zelle).
2. Nano, DCF-1 und Antenne in die Clips im Deckel drücken, USB-C-Buchse unten links. Die Antenne möglichst weit
   weg von Nano und Kabeln.
3. Deckel einklipsen (öffnen: unten mittig mit einem Schraubendreher hebeln).
4. Aufhängen an einem Nagel in der Mitte oder an zweien links/rechts (Kopf ≤ 9 mm, 4–5 mm aus der Wand).
   Am besten quer zur Richtung Frankfurt, dann ist der Empfang am besten.

## 4. Firmware flashen

1. Arduino IDE, Board **Arduino Nano** (bei Klonen ggf. Prozessor „ATmega328P (Old Bootloader)“).
2. Bibliotheken: **Adafruit NeoPixel**, **Time**, **DCF77Receiver ≥ 1.1**.
3. `firmware/wordClock/wordClock.ino` öffnen, oben ggf. anpassen: Pins, `DCF_INVERTIERT`, `HELL_MAX`
   (begrenzt den Strom), LDR-Grenzen. Hochladen.
4. Beim Start leuchten die Reihen nacheinander blau (Zickzack-Test). Nach zwei gültigen Telegrammen in Folge
   (mindestens 2 Minuten) zeigt die Uhr die Zeit (MEZ/MESZ) und synchronisiert danach jede Minute nach.
