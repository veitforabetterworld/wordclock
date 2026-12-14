// Wortuhr v2 – Testdruck: eine einzelne Zelle (20-mm-Raster) mit Buchstabe, Lichtkammer und Schraubdomen.
// Gleicher Aufbau wie die Front (gehaeuse/wordclock.scad): schwarze Frontplatte mit durchgeschnittenem
// Buchstaben, transparente Schicht (3 Layer) vorne im Buchstaben, Kammerwaende 1,2 mm mit Rippen in die
// Fraesschlitze, zwei Schraubdome (oben rechts, unten links).
// Damit lassen sich Schrift, Lichtdurchlass, Materialpaarung und die M2-Verschraubung pruefen.
//
// Druck wie die Front: Sichtseite nach unten, beide Teile als ein Objekt laden, 0,2 mm Schichthoehe.
//   openscad -D part=\"test\"      -o test_B.stl       testbuchstabe.scad
//   openscad -D part=\"test_klar\" -o test_B_klar.stl  testbuchstabe.scad
use <../hardware/ws2812b-snap-panel/mechanik/snap_panel.scad>

part = "baugruppe";     // baugruppe | test | test_klar
letter = "B";
letter_size = 14;       // wie in wordclock.scad

P  = 20;                                    // Raster (sp_pitch)
T  = 1.2;                                   // Kammerwand (sp_grid_t), mittig auf der Zellgrenze wie in der Front
CH = 12;                                    // Kammertiefe LED-Platine bis Front (sp_chamber)
FT = 2.0;                                   // Frontplatte (sp_front_t)
ST = 0.6;                                   // transparente Schicht (sp_skin_t)
O  = P + T;                                 // Aussenmass: Waende halb innen, halb aussen
H  = CH + FT;

module test() difference() {
    union() {
        // Kammerwaende
        linear_extrude(CH + 0.01) difference() {     // 0,01 in die Frontplatte, damit beides verschmilzt
            square(O, center = true);
            square(P - T, center = true);
        }
        // Frontplatte
        translate([0, 0, CH]) linear_extrude(FT) square(O, center = true);
        // Schraubdome wie in der Front, beide Loecher (z = 0 ist hier die Oberseite der LED-Platine)
        sp_posts(1, 1, 0, "beide", ch = CH);
        // Rippen in die Fraesschlitze an allen vier Kanten (wie zwischen den Kammern der Front),
        // Kantenmitte frei fuer den Steg. Ragen unter z = 0 in die Platine.
        sp_fins(1, 1, 0, outer = true);
    }
    // Buchstabe ganz durch die Frontplatte
    translate([0, 0, CH - 0.01]) linear_extrude(FT + 0.02) sp_letters_2d([letter], 1, 1, letter_size);
}
module test_klar() translate([0, 0, H - ST]) linear_extrude(ST) sp_letters_2d([letter], 1, 1, letter_size);

if (part == "test") rotate([180, 0, 0]) translate([0, 0, -H]) test();                 // Sichtseite unten
else if (part == "test_klar") rotate([180, 0, 0]) translate([0, 0, -H]) test_klar();
else {
    color("dimgray") test();
    color("lightblue", 0.7) test_klar();
}
