// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Huisstijl voor heel BUTT. Bijna alle widgets gebruiken dezelfde paar FLTK-kleuren,
// -lettertypen en -randen; die worden hier één keer vervangen. Zo blijft de code van
// BUTT (en het samenvoegen met nieuwe versies) vrijwel onaangeraakt.

#include "preek_theme.h"

#include "FLTK/flgui.h"
#include "gettext.h"
#include "preek_style.h"

#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Scrollbar.H>
#include <FL/Fl_Slider.H>
#include <FL/Fl_Tabs.H>

#include <cstring>

namespace preek {

namespace {

Fl_Color box_color(Fl_Color c)
{
    return Fl::draw_box_active() ? c : fl_inactive(c);
}

// Knoppen: pil met dunne rand (een vierkante knop wordt rond). Grote vlakken,
// zoals het display, krijgen kleine ronde hoeken.
void draw_button_box(int x, int y, int w, int h, Fl_Color c)
{
    if (h <= 36 && w >= h) {
        fill_pill(x, y, w, h, box_color(c));
        stroke_pill(x, y, w, h, box_color(C_LINE_DARK));
    }
    else {
        fill_round_rect(x, y, w, h, RADIUS, box_color(c));
        stroke_round_rect(x, y, w, h, RADIUS, box_color(C_LINE_DARK));
    }
}

// Velden, keuzelijsten, vinkvakjes
void draw_field_box(int x, int y, int w, int h, Fl_Color c)
{
    int r = (w < 20 || h < 20) ? 2 : RADIUS;
    fill_round_rect(x, y, w, h, r, box_color(c));
    stroke_round_rect(x, y, w, h, r, box_color(C_LINE_DARK));
}

// Keuzelijsten en pijltjes. Het kleine vlak achter een pijltje krijgt geen eigen rand,
// anders staat er een kader in een kader.
void draw_up_box(int x, int y, int w, int h, Fl_Color c)
{
    if (w <= 24 && h <= 30) {
        fl_rectf(x + 1, y + 1, w - 2, h - 2, box_color(c));
        return;
    }
    draw_field_box(x, y, w, h, c);
}

void draw_field_frame(int x, int y, int w, int h, Fl_Color)
{
    stroke_round_rect(x, y, w, h, RADIUS, box_color(C_LINE_DARK));
}

// Kader rond een groep instellingen
void draw_group_frame(int x, int y, int w, int h, Fl_Color)
{
    stroke_round_rect(x, y, w, h, RADIUS, C_LINE);
}

// Vlak met dunne rand: log, tabbladen, menu's
void draw_flat_box(int x, int y, int w, int h, Fl_Color c)
{
    fl_rectf(x, y, w, h, box_color(c));
    fl_rect(x, y, w, h, C_LINE);
}

void draw_flat_frame(int x, int y, int w, int h, Fl_Color)
{
    fl_rect(x, y, w, h, C_LINE);
}

// Schuifknop: altijd oranje, ook als hij klein is (mixer, equalizer)
const Fl_Boxtype KNOB_BOX = static_cast<Fl_Boxtype>(FL_FREE_BOXTYPE + 40);

void draw_knob(int x, int y, int w, int h, Fl_Color)
{
    fill_round_rect(x, y, w, h, 3, box_color(C_ACCENT));
    stroke_round_rect(x, y, w, h, 3, box_color(C_ACCENT_HOT));
}

// Keuzerondjes
void draw_round_box(int x, int y, int w, int h, Fl_Color c)
{
    fl_color(box_color(c));
    fl_pie(x, y, w, h, 0, 360);
    fl_color(box_color(C_LINE_DARK));
    fl_arc(x, y, w, h, 0, 360);
}

void set_index(Fl_Color index, Fl_Color rgb)
{
    uchar r, g, b;
    Fl::get_color(rgb, r, g, b);
    Fl::set_color(index, r, g, b);
}

// De belangrijkste knop van een venster is oranje, zoals Versturen.
bool is_primary(const Fl_Widget *w)
{
    const char *l = w->label();
    return l != nullptr && (std::strcmp(l, gettext("&Save")) == 0 || std::strcmp(l, gettext("&ADD")) == 0);
}

void style_widget(Fl_Widget *w)
{
    if (Fl_Tabs *tabs = dynamic_cast<Fl_Tabs *>(w)) {
        tabs->selection_color(C_ACCENT);
    }
    else if (dynamic_cast<Fl_Scrollbar *>(w) != nullptr) {
        // een schuifbalk is in FLTK ook een Fl_Slider; die blijft rustig
    }
    else if (Fl_Slider *slider = dynamic_cast<Fl_Slider *>(w)) {
        slider->slider(KNOB_BOX);
        slider->selection_color(C_ACCENT);
    }
    else if (Fl_Choice *choice = dynamic_cast<Fl_Choice *>(w)) {
        choice->color(C_WHITE);
    }
    else if (dynamic_cast<Fl_Button *>(w) != nullptr && w->box() == FL_ENGRAVED_BOX) {
        bool primary = is_primary(w);
        w->color(primary ? C_ACCENT : FL_BACKGROUND_COLOR, primary ? C_ACCENT_HOT : C_LINE);
    }

    if (Fl_Group *g = w->as_group()) {
        for (int i = 0; i < g->children(); ++i) {
            style_widget(g->child(i));
        }
    }
}

} // namespace

Fl_Color theme_live_color()
{
    return C_ACCENT;
}

Fl_Color theme_standby_color()
{
    return C_STANDBY;
}

void theme_colors()
{
    setup_fonts();
    // Alle tekst van BUTT in Archivo; vet wordt Archivo Black, zoals op de website
    Fl::set_font(FL_HELVETICA, F_TEXT);
    Fl::set_font(FL_HELVETICA_BOLD, F_HEAD);

    Fl::background(0xF7, 0xF7, 0xF7);
    Fl::background2(0xFF, 0xFF, 0xFF);
    Fl::foreground(0x21, 0x21, 0x21);
    set_index(FL_SELECTION_COLOR, C_ACCENT);

    Fl::set_boxtype(FL_ENGRAVED_BOX, draw_button_box, 2, 2, 4, 4);
    Fl::set_boxtype(FL_EMBOSSED_BOX, draw_button_box, 2, 2, 4, 4);
    Fl::set_boxtype(FL_ENGRAVED_FRAME, draw_group_frame, 2, 2, 4, 4);
    Fl::set_boxtype(FL_EMBOSSED_FRAME, draw_group_frame, 2, 2, 4, 4);
    Fl::set_boxtype(FL_UP_BOX, draw_up_box, 2, 2, 4, 4);
    Fl::set_boxtype(FL_DOWN_BOX, draw_field_box, 2, 2, 4, 4);
    Fl::set_boxtype(FL_UP_FRAME, draw_field_frame, 2, 2, 4, 4);
    Fl::set_boxtype(FL_DOWN_FRAME, draw_field_frame, 2, 2, 4, 4);
    Fl::set_boxtype(FL_THIN_UP_BOX, draw_flat_box, 1, 1, 2, 2);
    Fl::set_boxtype(FL_THIN_DOWN_BOX, draw_flat_box, 1, 1, 2, 2);
    Fl::set_boxtype(FL_THIN_UP_FRAME, draw_flat_frame, 1, 1, 2, 2);
    Fl::set_boxtype(FL_THIN_DOWN_FRAME, draw_flat_frame, 1, 1, 2, 2);
    Fl::set_boxtype(FL_SHADOW_BOX, draw_flat_box, 1, 1, 2, 2);
    Fl::set_boxtype(KNOB_BOX, draw_knob, 2, 2, 4, 4);
    Fl::set_boxtype(FL_ROUND_UP_BOX, draw_round_box, 3, 3, 6, 6);
    Fl::set_boxtype(FL_ROUND_DOWN_BOX, draw_round_box, 3, 3, 6, 6);
    Fl::set_boxtype(FL_GTK_THIN_UP_BOX, draw_flat_box, 1, 1, 2, 2);
}

void theme_apply(flgui *gui)
{
    if (gui == nullptr) {
        return;
    }
    theme_colors();

    Fl_Widget *windows[] = {gui->window_main,           gui->window_cfg,
                            gui->window_add_srv,        gui->window_add_icy,
                            gui->window_donate_crypto,  gui->window_stream_codec_settings,
                            gui->window_rec_codec_settings, gui->window_mixer,
                            gui->window_missing_aac_lib};
    for (Fl_Widget *w : windows) {
        if (w != nullptr) {
            style_widget(w);
        }
    }

    // Stop en start hadden witte tekens op grijs; op een lichte knop moeten ze donker zijn
    gui->button_disconnect->labelcolor(C_TEXT);
    gui->button_connect->labelcolor(C_TEXT);
    gui->info_output->box(FL_THIN_DOWN_BOX);
}

} // namespace preek
