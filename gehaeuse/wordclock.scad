// Wortuhr v2 – Gehaeuse (OpenSCAD), 11 x 11 Buchstaben im 20-mm-Raster
//
// Zwei Teile:
//   front   Rahmen + Front mit Buchstaben + Lichtkammern. Die LED-Panels werden von hinten
//           an die Schraubdome geschraubt (M2-Kunststoffschrauben 2,2 x 6,5).
//   deckel  Rueckdeckel, wird eingeklipst. Innen: Arduino Nano, DCF-1-Platine und Ferritantenne (Clips),
//           USB-C-Buchsenplatine (5 V) an der Unterkante, drei Aufhaengungen wie beim Bilderrahmen
//           (Butternut-Form, an einem Nagel in der Mitte oder an zwei Naegeln links/rechts).
// Gesamttiefe ca. 29 mm (haengt von der Antennendicke DCF_ANT ab).
//
// Benoetigt das Submodul hardware/ws2812b-snap-panel:  git submodule update --init
//
// Export (Front mit der Sichtseite nach unten drucken, Deckel mit der Aussenseite nach unten):
//   openscad -D part=\"front\"       -o stl/front.stl        wordclock.scad
//   openscad -D part=\"front_klar\"  -o stl/front_klar.stl   wordclock.scad
//   openscad -D part=\"deckel\"      -o stl/deckel.stl       wordclock.scad
use <../hardware/ws2812b-snap-panel/mechanik/snap_panel.scad>

part = "baugruppe";      // baugruppe | front | front_klar | deckel | bild
letter_size = 14;        // groesster Wert, bei dem Ö (17,5 mm hoch) und W (16,3 mm breit) in die 18,8-mm-Kammer passen
POSTS = "beide";         // zwei Schraubdome je Zelle (beide M2-Loecher der Zelle)

FINS = true;             // Kammerwaende greifen an jeder Zellkante in die Fraesschlitze (kein Streulicht)

ROWS = 11; COLS = 11;
// " " = leer. Das V in Reihe 1 (zwischen ES und IST) ist zugleich die Statusanzeige fuer den DCF77-Empfang.
LETTERS = [
    "ESVISTGVIER",
    "ZEHNEUNACHT",
    "WDREINSECHS",
    "ELFÜNFZWÖLF",
    "ISIEBENEVOR",
    "NACHUHRHALB",
    "DREIVIERTEL",
    "VIERZEHNEUN",
    "ACHTWELFÜNF",
    "SIEBENZWÖLF",
    "EDREINSECHS",
];

// ---------------- Elektronik im Deckel ----------------
// Pollin DCF-1: Platine und Ferritantenne. MASSE BITTE NACHMESSEN und hier eintragen.
DCF_PCB = [25.0, 11.5, 1.0];     // Laenge, Breite, Dicke
DCF_ANT = [60, 10];              // Ferritantenne: Laenge, Durchmesser an der dicksten Stelle (Spule)
// Hoehe des Elektronikraums: das dickste Teil ist die Antenne (liegt in einer Mulde im Deckel),
// dazu 1 mm Luft unter der LED-Platine (Loetstellen/Beinchen).
CAV = DCF_ANT[1] + 1 - sp_cover_t() + 1;

I = sp_inner(ROWS, COLS);
// Positionen (Deckelinnenseite, Blick von hinten = x gespiegelt zur Front, hier in Frontkoordinaten)
NANO_POS = [-I[0] / 2 + 40, -I[1] / 2 + 30];   // unten links (von vorn gesehen)
USBC_X   = -30;                                  // USB-C-Buchse unten, links der Mitte
ANT_POS  = [0, I[1] / 2 - 50];                  // Antenne oben (unter der mittleren Aufhaengung), weit weg vom Nano
DCF_POS  = [I[0] / 2 - 40, I[1] / 2 - 45];      // DCF-Platine oben rechts
LDR = [I[0] / 8, 5];                             // LDR-Loch unten: x, Hoehe ueber Deckel

module electronics() {
    translate([NANO_POS[0], NANO_POS[1], sp_cover_t() - 0.01]) sp_nano_holder();
    translate([ANT_POS[0], ANT_POS[1], 0]) sp_rod_clip(DCF_ANT[1], DCF_ANT[0]);
    translate([DCF_POS[0], DCF_POS[1], sp_cover_t() - 0.01]) sp_pcb_clip(DCF_PCB[0], DCF_PCB[1], DCF_PCB[2]);
}

module front()       sp_front(LETTERS, ROWS, COLS, size = letter_size, cav = CAV, ldr = LDR, usbc_x = USBC_X,
                              posts = POSTS, fins = FINS);
module front_clear() sp_front_clear(LETTERS, ROWS, COLS, size = letter_size, cav = CAV);
module deckel() difference() {
    sp_cover(ROWS, COLS, usbc_x = USBC_X) electronics();
    translate([ANT_POS[0], ANT_POS[1], 0]) sp_rod_cut(DCF_ANT[1], DCF_ANT[0]);
}

// ---------------- Bild fuer die README ----------------
// Front von vorn, leuchtende Woerter in den Farben der Firmware: [Reihe, Spalte, Laenge, Farbe].
// "ES IST DREI VOR DREIVIERTEL FÜNF" (16:42)
BILD = [
    [0, 0, 2, "#ffd84a"], [0, 3, 3, "#ffd84a"],      // ES IST (gelb)
    [2, 1, 4, "#d873ff"],                            // DREI (lila, Minuten)
    [4, 8, 3, "#5ee870"],                            // VOR (gruen)
    [6, 0, 11, "#5a95ff"],                           // DREIVIERTEL (blau)
    [8, 7, 4, "#ff5a4f"],                            // FÜNF (rot, Stunde)
];
function join(v, i = 0) = i >= len(v) ? "" : str(v[i], join(v, i + 1));
function an(r, c, f) = len([for (w = BILD) if (w[0] == r && c >= w[1] && c < w[1] + w[2] && (f == undef || w[3] == f)) 1]) > 0;
function maske(f, aus = false) = [for (r = [0:ROWS - 1])
    join([for (c = [0:COLS - 1]) (aus ? !an(r, c) : an(r, c, f)) ? LETTERS[r][c] : " "])];
module bild() {
    color("#1b1b1b") front();
    color("#454545") translate([0, 0, H - sp_skin_t()]) linear_extrude(sp_skin_t())
        sp_letters_2d(maske(undef, true), ROWS, COLS, letter_size);
    for (f = [for (i = [0:len(BILD) - 1]) if (len([for (j = [0:i - 1]) if (i > 0 && BILD[j][3] == BILD[i][3]) 1]) == 0) BILD[i][3]])
        color(f) translate([0, 0, H - sp_skin_t()]) linear_extrude(sp_skin_t() + 0.02)
            sp_letters_2d(maske(f), ROWS, COLS, letter_size);
}

H = sp_height(CAV);
if (part == "front") rotate([180, 0, 0]) translate([0, 0, -H]) front();             // Sichtseite unten
else if (part == "front_klar") rotate([180, 0, 0]) translate([0, 0, -H]) front_clear();
else if (part == "deckel") deckel();
else if (part == "bild") bild();
else {
    color("dimgray") front();
    color("lightblue", 0.7) front_clear();
    color("tan") translate([0, 0, -40]) deckel();
}
