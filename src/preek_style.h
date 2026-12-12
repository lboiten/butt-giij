// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Huisstijl van geloofinijsselstein.nl: kleuren, lettertypen en tekenhulpen, gedeeld
// door het paneel Preekgegevens (preek_window.cpp) en de rest van BUTT (preek_theme.cpp).

#ifndef PREEK_STYLE_H
#define PREEK_STYLE_H

#include <FL/Enumerations.H>
#include <FL/fl_draw.H>

namespace preek {

// Huisstijl (zie het prompt-document): kleuren
const Fl_Color C_ACCENT = fl_rgb_color(0xFF, 0xA0, 0x00);
const Fl_Color C_ACCENT_HOT = fl_rgb_color(0xEF, 0x81, 0x0B);
const Fl_Color C_ACCENT_TEXT = fl_rgb_color(0xB3, 0x5E, 0x00);
const Fl_Color C_TEXT = fl_rgb_color(0x21, 0x21, 0x21);
const Fl_Color C_MUTED = fl_rgb_color(0x5E, 0x63, 0x68);
const Fl_Color C_HEADER = fl_rgb_color(0x21, 0x21, 0x21);
const Fl_Color C_BG = fl_rgb_color(0xF7, 0xF7, 0xF7);
const Fl_Color C_LINE = fl_rgb_color(0xE0, 0xE0, 0xE0);
const Fl_Color C_LINE_DARK = fl_rgb_color(0xBD, 0xBD, 0xBD);
const Fl_Color C_WHITE = fl_rgb_color(0xFF, 0xFF, 0xFF);
const Fl_Color C_STANDBY = fl_rgb_color(0xFF, 0xD9, 0x99); // licht oranje: verbonden, niet live
const Fl_Color C_LIVE_OFF = fl_rgb_color(0x9E, 0x9E, 0x9E);

// Lettertypen (eigen indexen boven FL_FREE_FONT)
const Fl_Font F_TEXT = FL_FREE_FONT + 20;
const Fl_Font F_HEAD = FL_FREE_FONT + 21;

const int RADIUS = 4; // ronde hoek van velden en vlakken

// ---------- tekenhulpen: ronde hoeken met een vaste straal ----------

inline void fill_round_rect(int x, int y, int w, int h, int r, Fl_Color c)
{
    fl_color(c);
    fl_rectf(x + r, y, w - 2 * r, h);
    fl_rectf(x, y + r, w, h - 2 * r);
    fl_pie(x, y, 2 * r, 2 * r, 90, 180);
    fl_pie(x + w - 2 * r, y, 2 * r, 2 * r, 0, 90);
    fl_pie(x, y + h - 2 * r, 2 * r, 2 * r, 180, 270);
    fl_pie(x + w - 2 * r, y + h - 2 * r, 2 * r, 2 * r, 270, 360);
}

inline void stroke_round_rect(int x, int y, int w, int h, int r, Fl_Color c)
{
    fl_color(c);
    fl_line(x + r, y, x + w - r - 1, y);
    fl_line(x + r, y + h - 1, x + w - r - 1, y + h - 1);
    fl_line(x, y + r, x, y + h - r - 1);
    fl_line(x + w - 1, y + r, x + w - 1, y + h - r - 1);
    fl_arc(x, y, 2 * r, 2 * r, 90, 180);
    fl_arc(x + w - 2 * r - 1, y, 2 * r, 2 * r, 0, 90);
    fl_arc(x, y + h - 2 * r - 1, 2 * r, 2 * r, 180, 270);
    fl_arc(x + w - 2 * r - 1, y + h - 2 * r - 1, 2 * r, 2 * r, 270, 360);
}

inline void fill_pill(int x, int y, int w, int h, Fl_Color c)
{
    int r = h / 2;
    fl_color(c);
    fl_pie(x, y, h, h, 90, 270);
    fl_pie(x + w - h, y, h, h, -90, 90);
    fl_rectf(x + r, y, w - 2 * r, h); // niet w - h: bij een oneven hoogte blijft er dan een streep open
}

inline void stroke_pill(int x, int y, int w, int h, Fl_Color c)
{
    int r = h / 2;
    fl_color(c);
    fl_arc(x, y, h, h, 90, 270);
    fl_arc(x + w - h - 1, y, h, h, -90, 90);
    fl_line(x + r, y, x + w - r - 1, y);
    fl_line(x + r, y + h - 1, x + w - r - 1, y + h - 1);
}

// Laadt de meegeleverde lettertypen (één keer) en zet ze op F_TEXT en F_HEAD.
void setup_fonts();

} // namespace preek

#endif
