/*
 * Wortuhr v2 – 11 x 11 Buchstaben, WS2812B-Snap-Panels (20-mm-Raster), Zeit per DCF77
 *
 * Hardware (Arduino Nano, ohne Stiftleisten im Rueckdeckel eingeklipst):
 *   D6  -> DI der ersten LED (Reihe 1 links oben), 330-Ohm-Widerstand in Reihe empfohlen
 *   D2  <- DCF77-Empfaenger (Pollin DCF-1) Pin T
 *          DCF-1: VDD -> 3V3 des Nano, GND -> GND, PON -> GND (Empfaenger immer an)
 *   A0  <- LDR gegen GND, 10 kOhm von A0 nach 5V (dunkel = hoher Wert)
 *   5V-Netzteil (>= 3 A) direkt an die Panels (5V/GND-Loetpunkte) und an 5V/GND des Nano
 *
 * LED-Reihenfolge: Zickzack. Reihe 1 (oben) laeuft nach rechts, Reihe 2 nach links usw.
 * Die Reihenenden werden von Hand verbunden (DO der letzten LED -> DI der ersten LED der naechsten Reihe).
 *
 * Bibliotheken: Adafruit NeoPixel, Time (TimeLib), DCF77Receiver (D:\Arduino\libraries\DCF77Receiver, ab v1.1)
 * Serieller Monitor: 9600 Baud (DCF77-Diagnose)
 */
#include <Adafruit_NeoPixel.h>
#include <TimeLib.h>
#include <DCF77Receiver.h>

// ---------------- Einstellungen ----------------
#define PIN_LED          6
#define PIN_DCF77        2
#define PIN_LDR          A0
#define DCF_INVERTIERT   false   // true, falls das Modul waehrend des Impulses LOW liefert

#define ROWS 11
#define COLS 11
#define NUMPIXELS (ROWS * COLS)
#define ERSTE_REIHE_NACH_RECHTS true

#define HELL_MAX         110     // maximale Helligkeit je Farbkanal (Strom! 121 LEDs)
#define HELL_MIN         6       // minimale Helligkeit bei Dunkelheit
#define LDR_HELL         20      // analogRead bei hellem Raum
#define LDR_DUNKEL       300     // analogRead bei dunklem Raum

// Statusanzeige (Zeile 1, Spalte 3 – das V zwischen ES und IST): zeigt bis zur ersten
// Synchronisation den DCF77-Empfang (blinkt im Sekundentakt = guter Empfang).
#define STATUS_R 0
#define STATUS_C 2

Adafruit_NeoPixel pixels(NUMPIXELS, PIN_LED, NEO_GRB + NEO_KHZ800);
DCF77 dcf(PIN_DCF77);

// ---------------- Buchstabenfeld ----------------
//  0  E S * I S T _ V I E R
//  1  Z E H N E U N A C H T
//  2  W D R E I N S E C H S
//  3  E L F Ü N F Z W Ö L F
//  4  I S I E B E N E V O R
//  5  N A C H U H R H A L B
//  6  D R E I V I E R T E L
//  7  V I E R Z E H N E U N
//  8  A C H T W E L F Ü N F
//  9  S I E B E N Z W Ö L F
// 10  E D R E I N S E C H S
struct Wort { uint8_t r, c, len; bool senkrecht; };

// Zahlen oben (Minuten vor/nach bzw. Stunde bei "... Uhr"), Index = Zahl % 12 (0 = zwoelf)
const Wort ZAHL_OBEN[12] = {
  {3, 6, 5, false}, {2, 3, 4, false}, {1, 0, 4, true}, {2, 1, 4, false}, {0, 7, 4, false}, {3, 2, 4, false},
  {2, 6, 5, false}, {4, 1, 6, false}, {1, 7, 4, false}, {1, 3, 4, false}, {1, 0, 4, false}, {3, 0, 3, false},
};
// Zahlen unten (Stunde bzw. Minuten nach "... Uhr")
const Wort ZAHL_UNTEN[12] = {
  {9, 6, 5, false}, {10, 3, 4, false}, {7, 4, 4, true}, {10, 1, 4, false}, {7, 0, 4, false}, {8, 7, 4, false},
  {10, 6, 5, false}, {9, 0, 6, false}, {8, 0, 4, false}, {7, 7, 4, false}, {7, 4, 4, false}, {8, 5, 3, false},
};
const Wort W_ES = {0, 0, 2, false}, W_IST = {0, 3, 3, false};
const Wort W_UHR = {5, 4, 3, false}, W_VIERTEL = {6, 4, 7, false}, W_HALB = {5, 7, 4, false},
           W_DREIVIERTEL = {6, 0, 11, false}, W_VOR = {4, 8, 3, false}, W_NACH = {5, 0, 4, false},
           W_VIERZEHN = {7, 0, 8, false};

// ---------------- LED-Zuordnung (Zickzack) ----------------
uint16_t pixelIndex(uint8_t r, uint8_t c) {
  bool rechts = ((r % 2) == 0) == ERSTE_REIHE_NACH_RECHTS;
  return (uint16_t)r * COLS + (rechts ? c : COLS - 1 - c);
}

void zeige(const Wort &w, uint32_t farbe, uint8_t len = 0) {
  if (len == 0) len = w.len;
  for (uint8_t i = 0; i < len; i++)
    pixels.setPixelColor(w.senkrecht ? pixelIndex(w.r + i, w.c) : pixelIndex(w.r, w.c + i), farbe);
}

// Zahl oben; ohneS: "EIN" statt "EINS" (ein Uhr)
void zahlOben(uint8_t n, uint32_t farbe, bool ohneS = false) {
  const Wort &w = ZAHL_OBEN[n % 12];
  zeige(w, farbe, (n % 12 == 1 && ohneS) ? 3 : 0);
}

void zahlUnten(uint8_t n, uint32_t farbe) {
  if (n == 14) { zeige(W_VIERZEHN, farbe); return; }
  if (n == 13) { zeige(ZAHL_UNTEN[3], farbe); zeige(ZAHL_UNTEN[10], farbe); return; }  // DREI + ZEHN
  zeige(ZAHL_UNTEN[n % 12], farbe);
}

// ---------------- Anzeige ----------------
// Logik wie Wortuhr v1: "es ist <h> Uhr <m>", "<m> nach/vor viertel/halb/dreiviertel <h+1>"
void zeigeZeit(uint8_t stunde, uint8_t minute, uint8_t hell) {
  pixels.clear();
  uint8_t h = stunde % 12, m5 = minute / 5, m15 = minute % 15;
  uint32_t gelb = pixels.Color(hell, hell, 0), lila = pixels.Color(hell, 0, hell),
           gruen = pixels.Color(0, hell, 0), blau = pixels.Color(0, 0, hell), rot = pixels.Color(hell, 0, 0);
  zeige(W_ES, gelb);
  zeige(W_IST, gelb);
  if (m5 == 0 || m5 == 1) {                     // ... Uhr (...)
    zahlOben(h, rot, h == 1);
    zeige(W_UHR, blau);
    if (m15) zahlUnten(m15, lila);
  } else {
    if (m15) {
      if (m5 == 3 || m5 == 6 || m5 == 7 || m5 == 9) {   // ... nach ...
        zahlOben(m15, lila);
        zeige(W_NACH, gruen);
      } else {                                           // ... vor ...
        zahlOben(15 - m15, lila);
        zeige(W_VOR, gruen);
      }
    }
    if (m5 >= 2 && m5 < 10)
      zeige((m5 == 2 || m5 == 3) ? W_VIERTEL : (m5 == 8 || m5 == 9) ? W_DREIVIERTEL : W_HALB, blau);
    zahlUnten(h + 1, rot);
  }
  pixels.show();
}

// Vor der ersten Synchronisation: "ES IST" schwach, Statusanzeige (V) folgt dem DCF77-Signal
void zeigeWarten(bool impuls, uint8_t hell) {
  pixels.clear();
  uint8_t d = hell / 4 + 1;
  zeige(W_ES, pixels.Color(d, d, 0));
  zeige(W_IST, pixels.Color(d, d, 0));
  pixels.setPixelColor(pixelIndex(STATUS_R, STATUS_C), impuls ? pixels.Color(0, hell, 0) : 0);
  pixels.show();
}

uint8_t helligkeit() {
  int v = constrain(analogRead(PIN_LDR), LDR_HELL, LDR_DUNKEL);
  return map(v, LDR_HELL, LDR_DUNKEL, HELL_MAX, HELL_MIN);
}

void setup() {
  Serial.begin(9600);
  Serial.println(F("Wortuhr v2 (DCF77)"));
  pixels.begin();
  pixels.clear();
  pixels.show();
  dcf.begin();
  dcf.setInverted(DCF_INVERTIERT);
  // kurzer LED-Test: alle Reihen nacheinander (prueft die Verdrahtung des Zickzacks)
  for (uint8_t r = 0; r < ROWS; r++) {
    for (uint8_t c = 0; c < COLS; c++) pixels.setPixelColor(pixelIndex(r, c), pixels.Color(0, 0, 20));
    pixels.show();
    delay(60);
  }
  delay(300);
}

void loop() {
  static int8_t letzteMinute = -1;
  static uint8_t letzteHell = 0;
  static bool letzterPegel = false;
  static unsigned long letzteLdr = 0;

  bool neu = dcf.poll();
  if (neu) {
    Serial.print(F("DCF77 synchronisiert, UTC+"));
    Serial.println(dcf.utcOffset());
  }

  // Helligkeit alle 2 s pruefen, nur bei deutlicher Aenderung neu anzeigen
  if (millis() - letzteLdr > 2000) {
    letzteLdr = millis();
    uint8_t h = helligkeit();
    if (abs((int)h - (int)letzteHell) > 4) { letzteHell = h; letzteMinute = -1; }
  }

  if (!dcf.synced()) {
    // Bis zur ersten gueltigen Zeit: Empfangsanzeige (nur bei Pegelwechsel neu senden)
    if (dcf.level() != letzterPegel || letzteMinute == -1) {
      letzterPegel = dcf.level();
      letzteMinute = 0;
      zeigeWarten(letzterPegel, letzteHell ? letzteHell : HELL_MAX);
    }
    return;
  }

  time_t lokal = now() + (time_t)dcf.utcOffset() * SECS_PER_HOUR;
  if (minute(lokal) != letzteMinute || neu) {
    letzteMinute = minute(lokal);
    zeigeZeit(hour(lokal), minute(lokal), letzteHell ? letzteHell : HELL_MAX);
  }
}
