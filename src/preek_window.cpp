// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Paneel Preekgegevens, ingebouwd in het hoofdvenster van BUTT (2026-12-10: was eerst
// een apart venster). Huisstijl van geloofinijsselstein.nl en de luisterpagina:
// kopbalk #212121, oranje pil voor Versturen, velden met ronde hoeken van 4 pixels,
// geen schaduwen of verlopen. Tekst minimaal ~16 pt: 21 pixels op Windows (96 dpi);
// op de Mac rekent FLTK in punten, daar is 16 even groot.

#include "preek_window.h"

#include "preek_core.h"

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Menu_Button.H>
#include <FL/Fl_Pixmap.H>
#include <FL/Fl_Return_Button.H>
#include <FL/Fl_Button.H>
#include <FL/fl_draw.H>

#ifdef _WIN32
#include <windows.h>
#elif defined(__APPLE__)
#include <CoreText/CoreText.h>
#include <limits.h>
#include <mach-o/dyld.h>
#endif

#include "preek_logo.xpm"

namespace preek {

namespace {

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
const Fl_Color C_LIVE_OFF = fl_rgb_color(0x9E, 0x9E, 0x9E);

// Lettertypen (eigen indexen boven FL_FREE_FONT)
const Fl_Font F_TEXT = FL_FREE_FONT + 20;
const Fl_Font F_HEAD = FL_FREE_FONT + 21;
#ifdef __APPLE__
const int SIZE_TEXT = 16;
const int SIZE_HEAD = 22;
#else
const int SIZE_TEXT = 21;
const int SIZE_HEAD = 26;
#endif

// Even breed als het hoofdvenster van BUTT (430).
const int W = 430;
const int HEADER_H = 50;
const int LOGO = 36;
const int PAD = 10;
const int LABEL_W = 84;
const int FH = 34;      // hoogte van een veld
const int ROW = FH + 8; // afstand tussen twee rijen
const int BTN_H = 38;
const int STATUS_H = 26;
const int H = HEADER_H + PAD + 4 * ROW + BTN_H + 4 + STATUS_H + PAD;
const int RADIUS = 4;

// Het paneel is één keer gebouwd; de widgets blijven leven tot BUTT stopt.
struct State {
    WindowActions actions;
    Fl_Group *win = nullptr;
    class RoundInput *datum = nullptr;
    class PillButton *agenda = nullptr;
    class ChoiceInput *serie = nullptr;
    class RoundInput *titel = nullptr;
    class ChoiceInput *spreker = nullptr;
    class PillButton *versturen = nullptr;
    Fl_Box *status = nullptr;
    class LiveBox *live = nullptr;
    bool fonts_ready = false;
};

State st;

// ---------- tekenhulpen: ronde hoeken met een vaste straal ----------

void fill_round_rect(int x, int y, int w, int h, int r, Fl_Color c)
{
    fl_color(c);
    fl_rectf(x + r, y, w - 2 * r, h);
    fl_rectf(x, y + r, w, h - 2 * r);
    fl_pie(x, y, 2 * r, 2 * r, 90, 180);
    fl_pie(x + w - 2 * r, y, 2 * r, 2 * r, 0, 90);
    fl_pie(x, y + h - 2 * r, 2 * r, 2 * r, 180, 270);
    fl_pie(x + w - 2 * r, y + h - 2 * r, 2 * r, 2 * r, 270, 360);
}

void stroke_round_rect(int x, int y, int w, int h, int r, Fl_Color c)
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

void fill_pill(int x, int y, int w, int h, Fl_Color c)
{
    int r = h / 2;
    fl_color(c);
    fl_pie(x, y, h, h, 90, 270);
    fl_pie(x + w - h, y, h, h, -90, 90);
    fl_rectf(x + r, y, w - h, h);
}

void stroke_pill(int x, int y, int w, int h, Fl_Color c)
{
    int r = h / 2;
    fl_color(c);
    fl_arc(x, y, h, h, 90, 270);
    fl_arc(x + w - h - 1, y, h, h, -90, 90);
    fl_line(x + r, y, x + w - r - 1, y);
    fl_line(x + r, y + h - 1, x + w - r - 1, y + h - 1);
}

// Dunne lijn rond het veld met 4 px hoeken.
void focus_or_idle_border(int x, int y, int w, int h, bool focused)
{
    stroke_round_rect(x, y, w, h, RADIUS, focused ? C_ACCENT_HOT : C_LINE_DARK);
}

// ---------- widgets ----------

// Tekstveld met ronde hoeken. Fl_Input tekent zelf geen achtergrond (FL_NO_BOX).
class RoundInput : public Fl_Input {
public:
    RoundInput(int x, int y, int w, int h) : Fl_Input(x, y, w, h)
    {
        box(FL_NO_BOX);
        color(C_WHITE);
        textcolor(C_TEXT);
        cursor_color(C_TEXT);
        selection_color(C_ACCENT);
        textfont(F_TEXT);
        textsize(SIZE_TEXT);
    }
    void draw() override
    {
        fill_round_rect(x(), y(), w(), h(), RADIUS, C_WHITE);
        focus_or_idle_border(x(), y(), w(), h(), Fl::focus() == this);
        drawtext(x() + 10, y() + 2, w() - 20, h() - 4);
    }
    int handle(int e) override
    {
        int r = Fl_Input::handle(e);
        if (e == FL_FOCUS || e == FL_UNFOCUS) {
            redraw();
        }
        return r;
    }
};

// Knop als pil. Versturen is oranje; Ophalen uit agenda is een rustige knop met een rand.
class PillButton : public Fl_Return_Button {
public:
    PillButton(int x, int y, int w, int h, const char *label, bool outline)
        : Fl_Return_Button(x, y, w, h, label), outline_(outline)
    {
        box(FL_NO_BOX);
        down_box(FL_NO_BOX);
        labelfont(F_TEXT);
        labelsize(SIZE_TEXT);
        labelcolor(C_TEXT);
        clear_visible_focus();
    }
    void draw() override
    {
        bool hot = (Fl::pushed() == this) || (Fl::belowmouse() == this);
        if (outline_) {
            fill_pill(x(), y(), w(), h(), hot ? C_LINE : C_BG);
            stroke_pill(x(), y(), w(), h(), C_LINE_DARK);
        }
        else {
            fill_pill(x(), y(), w(), h(), hot ? C_ACCENT_HOT : C_ACCENT);
        }
        if (Fl::focus() == this) {
            stroke_pill(x() - 3, y() - 3, w() + 6, h() + 6, C_ACCENT_HOT);
        }
        if (!active()) {
            labelcolor(C_LINE_DARK);
        }
        else {
            labelcolor(C_TEXT);
        }
        draw_label();
    }
    int handle(int e) override
    {
        int r = Fl_Return_Button::handle(e);
        if (e == FL_ENTER || e == FL_LEAVE || e == FL_PUSH || e == FL_RELEASE || e == FL_FOCUS || e == FL_UNFOCUS) {
            redraw();
        }
        return r;
    }

private:
    bool outline_;
};

// Escape voor FLTK-menunamen: / is een submenu, & een sneltoets.
std::string menu_escape(const std::string &s)
{
    std::string out;
    for (char c : s) {
        if (c == '/' || c == '\\') {
            out += '\\';
            out += c;
        }
        else if (c == '&') {
            out += "&&";
        }
        else {
            out += c;
        }
    }
    return out;
}

// Invoerveld met een kleine keuzeknop ernaast. Vrij typen mag ook.
class ChoiceInput : public Fl_Group {
public:
    ChoiceInput(int x, int y, int w, int h) : Fl_Group(x, y, w, h)
    {
        const int btn_w = 40;
        input_ = new RoundInput(x, y, w - btn_w - 6, h);
        menu_ = new Fl_Menu_Button(x + w - btn_w, y, btn_w, h);
        menu_->box(FL_NO_BOX);
        menu_->textfont(F_TEXT);
        menu_->textsize(SIZE_TEXT);
        menu_->color(C_BG);
        menu_->callback(&ChoiceInput::pick_cb, this);
        end();
    }
    RoundInput *input() { return input_; }

    void set_items(const std::vector<std::string> &items)
    {
        items_ = items;
        menu_->clear();
        for (size_t i = 0; i < items_.size(); ++i) {
            menu_->add(menu_escape(items_[i]).c_str(), 0, nullptr, reinterpret_cast<void *>(i + 1));
        }
    }

    void draw() override
    {
        // De knop tekent zichzelf: het Fl_Menu_Button hierboven heeft FL_NO_BOX.
        Fl_Group::draw();
        int bx = menu_->x();
        int by = menu_->y();
        int bw = menu_->w();
        int bh = menu_->h();
        fill_round_rect(bx, by, bw, bh, RADIUS, C_BG);
        stroke_round_rect(bx, by, bw, bh, RADIUS, C_LINE_DARK);
        // Pijltje naar beneden
        int cx = bx + bw / 2;
        int cy = by + bh / 2;
        fl_color(C_TEXT);
        fl_polygon(cx - 7, cy - 3, cx + 7, cy - 3, cx, cy + 4);
    }

private:
    static void pick_cb(Fl_Widget *w, void *data)
    {
        ChoiceInput *self = static_cast<ChoiceInput *>(data);
        const Fl_Menu_Item *item = static_cast<Fl_Menu_Button *>(w)->mvalue();
        if (item == nullptr) {
            return;
        }
        size_t idx = reinterpret_cast<size_t>(item->user_data());
        if (idx >= 1 && idx <= self->items_.size()) {
            self->input_->value(self->items_[idx - 1].c_str());
            self->input_->position(0);
            self->input_->take_focus();
        }
    }

    RoundInput *input_ = nullptr;
    Fl_Menu_Button *menu_ = nullptr;
    std::vector<std::string> items_;
};

// Kopbalk: rechts een bolletje dat oranje is als BUTT uitzendt.
class LiveBox : public Fl_Box {
public:
    LiveBox(int x, int y, int w, int h) : Fl_Box(x, y, w, h, "Live") {}
    void set_live(bool v)
    {
        if (v != live_) {
            live_ = v;
            redraw();
        }
    }
    void draw() override
    {
        fl_color(C_HEADER);
        fl_rectf(x(), y(), w(), h());
        int d = 14;
        int cx = x() + 4;
        int cy = y() + (h() - d) / 2;
        fl_color(live_ ? C_ACCENT : C_LIVE_OFF);
        fl_pie(cx, cy, d, d, 0, 360);
        fl_font(F_TEXT, SIZE_TEXT);
        fl_color(C_WHITE);
        fl_draw(live_ ? "Live" : "Niet live", x() + 4 + d + 8, y(), w() - d - 16, h(), FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    }

private:
    bool live_ = false;
};

// Tekst in de kopbalk of onder de velden, met de kleuren van de huisstijl.
Fl_Box *label_box(int x, int y, int w, int h, const char *text, Fl_Color c)
{
    Fl_Box *b = new Fl_Box(x, y, w, h, text);
    b->box(FL_NO_BOX);
    b->labelfont(F_TEXT);
    b->labelsize(SIZE_TEXT);
    b->labelcolor(c);
    b->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    return b;
}

class HeaderBar : public Fl_Box {
public:
    HeaderBar(int x, int y, int w, int h) : Fl_Box(x, y, w, h) {}
    void draw() override
    {
        fl_color(C_HEADER);
        fl_rectf(x(), y(), w(), h());
        // Logo links, in een wit vlak zodat het op de donkere balk leesbaar blijft
        int lx = x() + PAD;
        int ly = y() + (h() - LOGO) / 2;
        fl_color(C_WHITE);
        fl_rectf(lx, ly, LOGO, LOGO);
        static Fl_Pixmap logo(preek_logo_xpm);
        static Fl_Image *small = logo.copy(LOGO - 4, LOGO - 4);
        small->draw(lx + 2, ly + 2);
    }
};

// ---------- lettertypen ----------
// De meegeleverde lettertypen worden uit de programmamap geladen, zodat ze niet
// geïnstalleerd hoeven te zijn. Lukt dat niet, dan Segoe UI (Windows) of Helvetica Neue (Mac).

#ifdef _WIN32
bool load_private_font(const std::wstring &path)
{
    return AddFontResourceExW(path.c_str(), FR_PRIVATE, nullptr) > 0;
}

std::wstring exe_folder()
{
    wchar_t buf[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring p(buf, n);
    size_t slash = p.find_last_of(L"\\/");
    return slash == std::wstring::npos ? L"." : p.substr(0, slash);
}
#elif defined(__APPLE__)
bool register_font_file(const std::string &path)
{
    CFURLRef url = CFURLCreateFromFileSystemRepresentation(nullptr, reinterpret_cast<const UInt8 *>(path.c_str()),
                                                           static_cast<CFIndex>(path.size()), false);
    if (url == nullptr) {
        return false;
    }
    CFErrorRef err = nullptr;
    bool ok = CTFontManagerRegisterFontsForURL(url, kCTFontManagerScopeProcess, &err);
    if (!ok && err != nullptr && CFErrorGetCode(err) == kCTFontManagerErrorAlreadyRegistered) {
        ok = true;
    }
    if (err != nullptr) {
        CFRelease(err);
    }
    CFRelease(url);
    return ok;
}

std::string exe_folder()
{
    char buf[PATH_MAX];
    uint32_t size = sizeof(buf);
    if (_NSGetExecutablePath(buf, &size) != 0) {
        return ".";
    }
    std::string p(buf);
    size_t slash = p.find_last_of('/');
    return slash == std::string::npos ? "." : p.substr(0, slash);
}
#endif

void setup_fonts()
{
    if (st.fonts_ready) {
        return;
    }
    st.fonts_ready = true;

    bool archivo = false;
#ifdef _WIN32
    std::wstring dir = exe_folder() + L"\\fonts\\";
    bool a = load_private_font(dir + L"Archivo-Regular.ttf");
    bool b = load_private_font(dir + L"ArchivoBlack-Regular.ttf");
    archivo = a && b;
    if (archivo) {
        Fl::set_font(F_TEXT, "Archivo");
        Fl::set_font(F_HEAD, "Archivo Black");
    }
    else {
        Fl::set_font(F_TEXT, "Segoe UI");
        Fl::set_font(F_HEAD, "Segoe UI Black");
    }
#elif defined(__APPLE__)
    // In de app staan de lettertypen in Contents/Resources/fonts; naast een losse butt in fonts/.
    const std::string dirs[] = {exe_folder() + "/../Resources/fonts/", exe_folder() + "/fonts/"};
    for (const std::string &dir : dirs) {
        if (register_font_file(dir + "Archivo-Regular.ttf") && register_font_file(dir + "ArchivoBlack-Regular.ttf")) {
            archivo = true;
            break;
        }
    }
    if (archivo) {
        Fl::set_font(F_TEXT, "Archivo-Regular");
        Fl::set_font(F_HEAD, "ArchivoBlack-Regular");
    }
    else {
        Fl::set_font(F_TEXT, "HelveticaNeue");
        Fl::set_font(F_HEAD, "HelveticaNeue-Bold");
    }
#else
    (void)archivo;
    Fl::set_font(F_TEXT, FL_HELVETICA);
    Fl::set_font(F_HEAD, FL_HELVETICA_BOLD);
#endif
}

void on_fetch(Fl_Widget *, void *)
{
    if (st.actions.fetch_agenda) {
        st.actions.fetch_agenda();
    }
}

void on_send(Fl_Widget *, void *)
{
    if (st.actions.send) {
        st.actions.send();
    }
}

} // namespace

int panel_width()
{
    return W;
}

int panel_height()
{
    return H;
}

Fl_Group *panel_create(int x0, int y0, const WindowActions &actions)
{
    if (st.win != nullptr) {
        return st.win;
    }
    st.actions = actions;
    setup_fonts();

    Fl_Group *g = new Fl_Group(x0, y0, W, H);
    g->color(C_BG);
    g->box(FL_FLAT_BOX);

    new HeaderBar(x0, y0, W, HEADER_H);
    Fl_Box *title = label_box(x0 + PAD + LOGO + 12, y0, 230, HEADER_H, "Preekgegevens", C_WHITE);
    title->labelfont(F_HEAD);
    title->labelsize(SIZE_HEAD);
    st.live = new LiveBox(x0 + W - 120, y0, 112, HEADER_H);

    const int LX = x0 + PAD;           // labels
    const int FX = x0 + PAD + LABEL_W; // velden
    const int FW = W - LABEL_W - 2 * PAD;
    int y = y0 + HEADER_H + PAD;

    // Rij 1: Datum en Ophalen uit agenda
    label_box(LX, y, LABEL_W, FH, "Datum", C_TEXT);
    const int DATE_W = 126;
    st.datum = new RoundInput(FX, y, DATE_W, FH);
    st.agenda = new PillButton(FX + DATE_W + 8, y, FW - DATE_W - 8, FH, "Ophalen uit agenda", true);
    st.agenda->callback(on_fetch);
    y += ROW;

    // Rij 2: Serie
    label_box(LX, y, LABEL_W, FH, "Serie", C_TEXT);
    st.serie = new ChoiceInput(FX, y, FW, FH);
    y += ROW;

    // Rij 3: Titel
    label_box(LX, y, LABEL_W, FH, "Titel", C_TEXT);
    st.titel = new RoundInput(FX, y, FW, FH);
    y += ROW;

    // Rij 4: Spreker
    label_box(LX, y, LABEL_W, FH, "Spreker", C_TEXT);
    st.spreker = new ChoiceInput(FX, y, FW, FH);
    y += ROW;

    // Rij 5: Versturen (oranje pil) en daaronder de statusregel
    st.versturen = new PillButton(FX, y, 150, BTN_H, "Versturen", false);
    st.versturen->callback(on_send);
    y += BTN_H + 4;
    st.status = label_box(LX, y, W - 2 * PAD, STATUS_H, "", C_MUTED);

    g->end();
    // Het paneel groeit niet mee als het hoofdvenster groter wordt
    g->resizable(nullptr);

    st.win = g;
    st.serie->input()->value("");
    st.spreker->input()->value("");
    st.status->label("");
    return g;
}

void window_set_fields(const std::string &datum_nl, const std::string &serie,
                       const std::string &titel, const std::string &spreker)
{
    if (st.win == nullptr) {
        return;
    }
    st.datum->value(datum_nl.c_str());
    st.serie->input()->value(serie.empty() ? NO_SERIES : serie.c_str());
    st.titel->value(titel.c_str());
    st.spreker->input()->value(spreker.c_str());
}

void window_get_fields(std::string &datum_nl, std::string &serie,
                       std::string &titel, std::string &spreker)
{
    if (st.win == nullptr) {
        return;
    }
    datum_nl = st.datum->value();
    serie = st.serie->input()->value();
    if (serie == NO_SERIES) {
        serie = "";
    }
    titel = st.titel->value();
    spreker = st.spreker->input()->value();
}

void window_set_lists(const std::vector<std::string> &series,
                      const std::vector<std::string> &speakers)
{
    if (st.win == nullptr) {
        return;
    }
    st.serie->set_items(series_choices(series));
    st.spreker->set_items(speaker_choices(speakers));
}

void window_set_status(const std::string &text)
{
    if (st.win == nullptr) {
        return;
    }
    st.status->copy_label(text.c_str());
    st.status->redraw();
}

void window_set_live(bool live)
{
    if (st.live != nullptr) {
        st.live->set_live(live);
    }
}

void window_set_busy(bool busy)
{
    if (st.win == nullptr) {
        return;
    }
    if (busy) {
        st.agenda->deactivate();
    }
    else {
        st.agenda->activate();
    }
}

} // namespace preek
