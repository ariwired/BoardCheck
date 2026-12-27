/// @file
/// BoardCheck's icons, drawn in SVG to stay sharp on high resolution screens.
#pragma once

#include <FL/Fl_Image.H>

namespace boardcheck::gui {

/// The drawings that icon() can return.
enum class Icon { Logo, LinuxBoard, Microcontroller, NewBoard, Import, Model, Start, Stop, Report };

/// The image lives until the program closes.
Fl_Image* icon(Icon name, int size);

}
