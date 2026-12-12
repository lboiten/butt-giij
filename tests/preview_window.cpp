// GIIJ: voorbeeldprogramma voor het paneel Preekgegevens (alleen voor ontwikkeling).
// Toont het venster met voorbeeldgegevens zonder BUTT. Met de omgevingsvariabele
// PREEK_SNAPSHOT=<pad.ppm> wordt het venster eenmalig naar een PPM-bestand getekend.
// Bouwen en starten: zie scripts/preview-window.sh

#include "preek_core.h"
#include "preek_window.h"

#include <FL/Fl.H>
#include <FL/Fl_Image_Surface.H>
#include <FL/Fl_RGB_Image.H>
#include <FL/Fl_Double_Window.H>

#include <cstdio>
#include <cstdlib>

static void snapshot(Fl_Window *w, const char *path)
{
    Fl_Image_Surface *surf = new Fl_Image_Surface(w->w(), w->h());
    Fl_Surface_Device::push_current(surf);
    surf->draw(w, 0, 0);
    Fl_Surface_Device::pop_current();
    Fl_RGB_Image *img = surf->image();
    if (img != nullptr) {
        FILE *f = std::fopen(path, "wb");
        if (f != nullptr) {
            std::fprintf(f, "P6\n%d %d\n255\n", img->w(), img->h());
            int depth = img->d();
            int stride = img->ld() ? img->ld() : img->w() * depth;
            const unsigned char *base = reinterpret_cast<const unsigned char *>(img->data()[0]);
            for (int y = 0; y < img->h(); ++y) {
                for (int x = 0; x < img->w(); ++x) {
                    const unsigned char *px = base + y * stride + x * depth;
                    std::fwrite(px, 1, 3, f);
                }
            }
            std::fclose(f);
        }
        delete img;
    }
    delete surf;
}

int main()
{
    preek::WindowActions actions;
    actions.fetch_agenda = [] {};
    actions.send = [] {};
    Fl_Double_Window *win = new Fl_Double_Window(preek::panel_width(), preek::panel_height(), "Preekgegevens");
    preek::panel_create(0, 0, actions);
    win->end();
    preek::window_set_lists({"Advent", "Vastentijd", "Kerst"},
                            {"Ewoud Holsappel", "Desiree Onvlee"});
    preek::window_set_fields("13-12-2026", "Advent", "Ik ben bij je!", "Ewoud Holsappel");
    preek::window_set_status("Verstuurd om 10:02");
    preek::window_set_air(preek::Air::Standby);
    win->show();

    if (const char *out = std::getenv("PREEK_SNAPSHOT")) {
        Fl::wait(0.3);
        snapshot(win, out);
        return 0;
    }
    return Fl::run();
}
