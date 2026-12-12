//
// Copyright 2007-2018 by Daniel Noethen.
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2, or (at your option)
// any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//

#ifndef FL_MY_VALUE_SLIDER
#define FL_MY_VALUE_SLIDER

#include <stdlib.h>
#include <string.h>
#include <FL/fl_draw.H>
#include <FL/Fl.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Slider.H>
#include <FL/Fl_Tooltip.H>
#include <FL/Fl_Spinner.H>

#include "gettext.h"

class Fl_My_Value_Slider;

class My_Value_Input : public Fl_Value_Input {
  public:
    My_Value_Input(int x, int y, int w, int h, const char *label = 0) : Fl_Value_Input(x, y, w, h, label) {}

    void (*custom_callback)(Fl_Widget *, void *);
    void *data = NULL;

    int handle(int e)
    {
        switch (e) {
        case FL_KEYDOWN:
            if (Fl::event_key() == FL_Enter) {
                custom_callback(this, data);
                return 1;
            }
            break;
        }
        return Fl_Value_Input::handle(e);
    }
};

// VALUE SLIDER WITH FLOATING VALUE TIP
//
// The floating value shown while dragging is drawn with a plain Fl_Box that is
// added as a child of the slider's top-level window. Deliberately NOT a
// separate (top-level or sub-) window: a real window has to be created/mapped
// and positioned by the window system, and doing that while a mouse drag is in
// progress breaks the drag (this is especially fatal under Wayland, where a
// client can neither position a top-level window nor create a popup without the
// private FLTK API). An Fl_Box, on the other hand, is a normal widget: showing,
// moving and hiding it are pure FLTK operations (damage/redraw only), so they
// never interfere with the ongoing drag and work the same on every backend.
class Fl_My_Value_Slider : public Fl_Slider {
    Fl_Box *tipbox = NULL; // value tip, created lazily inside the top window
    char tip_suffix[8] = "";

    Fl_Window *window_value;
    My_Value_Input *input_value;

    // Create the value tip box as a child of the slider's top-level window on
    // first use. It cannot be created in the constructor because the top-level
    // window does not exist yet while the widget tree is being built.
    void ensure_tipbox()
    {
        if (tipbox != NULL)
            return;
        Fl_Window *topwin = top_window();
        if (topwin == NULL)
            return;
        Fl_Group *save = Fl_Group::current();
        topwin->begin();
        tipbox = new Fl_Box(0, 0, 10, 10);
        tipbox->box(FL_BORDER_BOX);
        tipbox->color(Fl_Color(175));
        tipbox->labelcolor(FL_BLACK);
        tipbox->labelsize(labelsize());
        tipbox->align(Fl_Align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE));
        tipbox->hide();
        topwin->end();
        Fl_Group::current(save);
    }

    void show_tip()
    {
        if (hide_tipwin == true)
            return;
        ensure_tipbox();
        if (tipbox == NULL)
            return;

        char text[48];
        snprintf(text, sizeof(text), "%.2f%s", value(), tip_suffix);
        tipbox->copy_label(text);

        // Size the box to fit the text.
        fl_font(tipbox->labelfont(), tipbox->labelsize());
        int tw = 0, th = 0;
        fl_measure(text, tw, th, 0);
        tw += 12;
        th += 8;

        // Position just right of the cursor, in coordinates relative to the top
        // window (Fl::event_x()/event_y() are well defined on every backend),
        // clamped so the tip stays fully visible inside the window.
        Fl_Window *topwin = top_window();
        int x = Fl::event_x() + 20;
        int y = Fl::event_y();
        if (topwin != NULL) {
            if (x + tw > topwin->w())
                x = topwin->w() - tw;
            if (y + th > topwin->h())
                y = topwin->h() - th;
        }
        if (x < 0)
            x = 0;
        if (y < 0)
            y = 0;

        tipbox->resize(x, y, tw, th);
        tipbox->show();
        if (topwin != NULL)
            topwin->redraw();
    }

    void hide_tip()
    {
        if (tipbox == NULL || tipbox->visible() == 0)
            return;
        tipbox->hide();
        Fl_Window *topwin = top_window();
        if (topwin != NULL)
            topwin->redraw();
    }

  public:
    float default_value = 0.0;
    bool hide_tipwin = false;

    Fl_My_Value_Slider(int x, int y, int w, int h, const char *l = 0) : Fl_Slider(x, y, w, h, l)
    {
        //     type(FL_HORIZONTAL);

        Fl_Group *save = Fl_Group::current(); // save current widget..
        // Detach from the current group so window_value is created as a real
        // top-level window and NOT as a subwindow of the GUI. Otherwise it
        // becomes a modal child that is mapped on launch and blocks the app.
        Fl_Group::current(0);
        create_value_window();
        Fl_Group::current(save); // ..then back to previous.
    }

    void value_cb2(const char *suffix)
    {
        strncpy(tip_suffix, suffix, sizeof(tip_suffix) - 1);
        tip_suffix[sizeof(tip_suffix) - 1] = '\0';
        // value_cb2 is also called while the config is loaded at startup (the
        // slider values are set programmatically). Only make the tip follow the
        // cursor when it is already on screen, i.e. during an active drag. The
        // tip is shown exclusively from the FL_PUSH handler.
        if (tipbox == NULL || tipbox->visible() == 0)
            return;
        show_tip();
    }

    void create_value_window()
    {
        int window_width = 180, window_height = 90;

        window_value = new Fl_Window(0, 0, window_width, window_height);
        window_value->user_data(this);
        window_value->set_modal();
        window_value->label(label());
        // window_value->border(0);
        // GIIJ: 2026-12-12 - huisstijl: gewone achtergrond in plaats van donkerder grijs

        /*    Fl_Box *title = new Fl_Box(0, 5, window_width, 10);
            title->label(label());
            title->align(FL_ALIGN_INSIDE);*/

        input_value = new My_Value_Input(5, 25, 165, 22);
        input_value->align(FL_ALIGN_TOP_LEFT);
        input_value->custom_callback = &input_value_cb_;

        Fl_Button *button_close = new Fl_Button(5, 55, 80, 22, _("Close"));
        button_close->box(FL_ENGRAVED_BOX);
        button_close->callback((Fl_Callback *)button_close_cb_);

        Fl_Button *button_ok = new Fl_Button(5 + 80 + 5, 55, 80, 22, _("Ok"));
        button_ok->box(FL_ENGRAVED_BOX);
        button_ok->callback((Fl_Callback *)button_ok_cb_);

        window_value->end();
    }

    // MARK: Callbacks

    // Close button
    static void button_close_cb_(Fl_Widget *widget, void *data)
    {
        Fl_Widget *p = widget;
        while (p->parent()) {
            p = p->parent();
        }

        ((Fl_My_Value_Slider *)p->user_data())->button_close_cb(widget, p->user_data());
    }
    void button_close_cb(Fl_Widget *widget, void *data) { this->window_value->hide(); }

    // ok button
    static void button_ok_cb_(Fl_Widget *widget, void *data)
    {
        Fl_Widget *p = widget;
        while (p->parent()) {
            p = p->parent();
        }

        ((Fl_My_Value_Slider *)p->user_data())->button_ok_cb(widget, data);
    }

    void button_ok_cb(Fl_Widget *button, void *data)
    {
        this->set_value(clamp(this->input_value->value()));
        this->do_callback();
        this->parent()->redraw();
        this->window_value->hide();
    }

    // input field
    static void input_value_cb_(Fl_Widget *widget, void *data)
    {
        Fl_Widget *p = widget;
        while (p->parent()) {
            p = p->parent();
        }

        ((Fl_My_Value_Slider *)p->user_data())->input_value_cb(widget, data);
    }

    void input_value_cb(Fl_Widget *button, void *data)
    {
        this->set_value(clamp(this->input_value->value()));
        this->do_callback();
        this->parent()->redraw();
    }

    int handle(int e)
    {
        switch (e) {
        case FL_PUSH:
            if (Fl::event_button() == FL_LEFT_MOUSE) {
                if (Fl::event_clicks()) // move slider to zero when double clicking
                {
                    // Consume the double-click so the next FL_PUSH is treated as a
                    // single click again. Without this, event_clicks() stays non-zero
                    // on Win/Linux and the next click is misdetected as a double-click,
                    // which makes the slider jump to default (no drag) and skips the
                    // tip. macOS resets the counter natively, hence no issue there.
                    Fl::event_clicks(0);
                    this->value(default_value);
                    this->do_callback();
                    this->parent()->redraw();
                    return 1;
                }
                show_tip();
            }
            if (Fl::event_button() == FL_RIGHT_MOUSE) {
                return 1;
            }

            break;
        case FL_RELEASE: // release mouse
            hide_tip();
            if (Fl::event_button() == FL_RIGHT_MOUSE) {
                char input_label[64];
                float current_slider_value = value();
                input_value->value(current_slider_value);
                window_value->position(Fl::event_x_root() - window_value->w() / 2, Fl::event_y_root() - window_value->h() - 15);

                if (this->minimum() < this->maximum()) {
                    snprintf(input_label, sizeof(input_label), "Min: %.2f    Max: %.2f", this->minimum(), this->maximum());
                }
                else {
                    snprintf(input_label, sizeof(input_label), "Min: %.2f    Max: %.2f", this->maximum(),
                             this->minimum()); // Reversed direction (for vertical sliders)
                }

                input_value->copy_label(input_label);
                input_value->take_focus();
                window_value->show();

                return 1;
            }
            break;
        case FL_HIDE:  // valuator goes away
        case FL_LEAVE: // leave focus
            // Make sure the tip closes when the slider loses the mouse/app closes
            hide_tip();
            break;
        }
        return (Fl_Slider::handle(e));
    }
};

#endif
