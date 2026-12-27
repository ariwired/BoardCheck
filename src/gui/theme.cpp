#include "gui/theme.hpp"

#include <FL/Fl.H>
#include <FL/Fl_Tooltip.H>
#include <FL/fl_ask.H>
#include <FL/fl_draw.H>

namespace boardcheck::gui {

namespace colors {
const Fl_Color FACE = fl_rgb_color(212, 208, 200);
const Fl_Color NAVY = fl_rgb_color(10, 36, 106);
const Fl_Color FIELD = fl_rgb_color(236, 233, 216);
const Fl_Color MUTED = fl_rgb_color(110, 110, 110);
const Fl_Color MODEL = fl_rgb_color(47, 127, 209);
const Fl_Color SKIPPED = fl_rgb_color(160, 160, 160);
const Fl_Color OK = fl_rgb_color(0, 170, 40);
const Fl_Color WARNING = fl_rgb_color(240, 180, 0);
const Fl_Color PROBLEM = fl_rgb_color(210, 20, 20);
const Fl_Color GRAPH = fl_rgb_color(0, 230, 0);
const Fl_Color GRAPH_GRID = fl_rgb_color(0, 90, 0);
}

namespace {

constexpr int TITLE_INDENT = 10;
constexpr int TITLE_PADDING = 4;

}

void applyTheme() {
    Fl::scheme("none");
    Fl::background(212, 208, 200);
    Fl::background2(255, 255, 255);
    Fl::set_color(FL_SELECTION_COLOR, 10, 36, 106);
#ifdef _WIN32
    Fl::set_font(FL_HELVETICA, " Tahoma");
    Fl::set_font(FL_HELVETICA_BOLD, "BTahoma");
#endif
    FL_NORMAL_SIZE = TEXT_SIZE;
    Fl_Tooltip::size(TEXT_SIZE);
    Fl::visible_focus(0);

    fl_ok = "OK";
    fl_close = "Fechar";
    fl_cancel = "Cancelar";
    fl_message_title_default("BoardCheck");
}

Fl_Color statusColor(Status status) {
    switch (status) {
        case Status::Skipped: return colors::SKIPPED;
        case Status::Ok: return colors::OK;
        case Status::Warning: return colors::WARNING;
        case Status::Problem: return colors::PROBLEM;
    }
    return FL_GRAY;
}

GroupBox::GroupBox(int x, int y, int width, int height, const char* title)
    : Fl_Group(x, y, width, height) {
    copy_label(title);
    labelsize(TEXT_SIZE);
    labelcolor(colors::NAVY);
    align(FL_ALIGN_INSIDE);
}

void GroupBox::draw() {
    fl_color(color());
    fl_rectf(x(), y(), w(), h());

    fl_font(FL_HELVETICA_BOLD, labelsize());
    const int titleHeight = fl_height();
    const int titleWidth = static_cast<int>(fl_width(label()));
    draw_box(FL_ENGRAVED_FRAME, x(), y() + titleHeight / 2, w(), h() - titleHeight / 2, color());

    fl_color(color());
    fl_rectf(x() + TITLE_INDENT - TITLE_PADDING, y(), titleWidth + 2 * TITLE_PADDING, titleHeight);
    fl_font(FL_HELVETICA_BOLD, labelsize());
    fl_color(labelcolor());
    fl_draw(label(), x() + TITLE_INDENT, y() + titleHeight - fl_descent());

    draw_children();
}

ValueField::ValueField(int x, int y, int labelWidth, int width, const char* label)
    : Fl_Output(x + labelWidth, y, width - labelWidth, LINE_HEIGHT - 3, label) {
    box(FL_THIN_DOWN_BOX);
    color(colors::FIELD);
    textcolor(colors::NAVY);
    cursor_color(colors::FIELD);
    textsize(TEXT_SIZE);
    labelsize(TEXT_SIZE);
}

void ValueField::setText(const std::string& text) {
    value(text.c_str());
    insert_position(0);
    copy_tooltip(text.c_str());
}

void drawLight(int x, int y, int size, Fl_Color color) {
    fl_draw_box(FL_DOWN_BOX, x, y, size, size, color);
    fl_color(fl_color_average(color, FL_WHITE, 0.4F));
    fl_rectf(x + 3, y + 3, size / 3, size / 4);
}

}
