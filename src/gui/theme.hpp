/// @file
/// The look of an old program: gray, beveled and with small letters.
#pragma once

#include <string>
#include <utility>

#include <FL/Enumerations.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Output.H>
#include <FL/Fl_Widget.H>

#include "core/report.hpp"

namespace boardcheck::gui {

inline constexpr int TEXT_SIZE = 12;
inline constexpr int LINE_HEIGHT = 22;
inline constexpr int MARGIN = 10;

/// The colors of the interface. FACE is the gray of Windows 2000, NAVY marks selections and values,
/// FIELD is the background of read-only fields, MUTED is for secondary text, MODEL is what belongs
/// to the model in the bars, and GRAPH is the green of the Task Manager.
namespace colors {
extern const Fl_Color FACE;
extern const Fl_Color NAVY;
extern const Fl_Color FIELD;
extern const Fl_Color MUTED;
extern const Fl_Color MODEL;
extern const Fl_Color SKIPPED;
extern const Fl_Color OK;
extern const Fl_Color WARNING;
extern const Fl_Color PROBLEM;
extern const Fl_Color GRAPH;
extern const Fl_Color GRAPH_GRID;
}

/// Uses FLTK's basic scheme, which has the bevels of 1990s interfaces.
void applyTheme();

/// The color of the light that stands for a status.
Fl_Color statusColor(Status status);

/// A frame with a title at the top, like those of old system information programs. The title is
/// painted by draw(), and not by the group around it.
class GroupBox : public Fl_Group {
public:
    GroupBox(int x, int y, int width, int height, const char* title);

protected:
    void draw() override;
};

/// A read-only field with a label on the left. Its value can be selected and copied, but there is
/// no cursor mark, because the field is not for typing.
class ValueField : public Fl_Output {
public:
    /// `x` is where the label starts; the box takes the rest of `width`.
    ValueField(int x, int y, int labelWidth, int width, const char* label);

    /// Text longer than the box is shown from its beginning.
    void setText(const std::string& text);
};

/// A small square light, beveled.
void drawLight(int x, int y, int size, Fl_Color color);

/// Connects a function to a widget's click or change. The function lives as long as the window,
/// which only closes with the program.
template <typename Action>
void onEvent(Fl_Widget& widget, Action action) {
    widget.callback([](Fl_Widget*, void* stored) { (*static_cast<Action*>(stored))(); },
                    new Action(std::move(action)));
}

}
