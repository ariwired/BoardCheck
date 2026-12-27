#include "gui/icons.hpp"

#include <map>
#include <string>
#include <utility>

#include <FL/Fl_SVG_Image.H>

namespace boardcheck::gui {

namespace {

const std::string OPENING =
    R"(<svg xmlns="http://www.w3.org/2000/svg" width="48" height="48" viewBox="0 0 48 48">)";

/// Green board with chip, connector and tracks: the base of other icons.
const std::string GREEN_BOARD = R"(
  <rect x="4" y="11" width="40" height="28" fill="#1f8a3b" stroke="#000000" stroke-width="1.5"/>
  <path d="M6 13 H42" stroke="#7fd694" stroke-width="1"/>
  <rect x="16" y="19" width="13" height="13" fill="#2b2b2b" stroke="#000000"/>
  <rect x="18" y="21" width="4" height="2" fill="#8a8a8a"/>
  <path d="M8 34 H16 M8 30 H13 M29 23 H34 M29 28 H33" stroke="#e8c547" stroke-width="1.2" fill="none"/>
  <rect x="35" y="16" width="9" height="7" fill="#c8ccd0" stroke="#000000"/>
  <rect x="35" y="26" width="9" height="7" fill="#c8ccd0" stroke="#000000"/>
  <path d="M8 15 h2 M12 15 h2 M16 15 h2 M20 15 h2 M24 15 h2 M28 15 h2" stroke="#e8c547" stroke-width="2"/>)";

const std::map<Icon, std::string> DRAWINGS = {
    {Icon::Logo, R"(
  <path d="M15 3 v8 M24 3 v8 M33 3 v8 M15 37 v8 M24 37 v8 M33 37 v8
           M3 15 h8 M3 24 h8 M3 33 h8 M37 15 h8 M37 24 h8 M37 33 h8"
        stroke="#000000" stroke-width="5"/>
  <path d="M15 4 v7 M24 4 v7 M33 4 v7 M15 37 v7 M24 37 v7 M33 37 v7
           M4 15 h7 M4 24 h7 M4 33 h7 M37 15 h7 M37 24 h7 M37 33 h7"
        stroke="#e8c547" stroke-width="3"/>
  <rect x="9" y="9" width="30" height="30" fill="#1f8a3b" stroke="#000000" stroke-width="1.8"/>
  <path d="M11 11.5 H37" stroke="#7fd694" stroke-width="1.4"/>
  <path d="M15 25 L21.5 31.5 L34 17" stroke="#000000" stroke-width="7.5" fill="none"/>
  <path d="M15 25 L21.5 31.5 L34 17" stroke="#ffffff" stroke-width="4.5" fill="none"/>)"},
    {Icon::LinuxBoard, GREEN_BOARD},
    {Icon::Microcontroller, R"(
  <path d="M15 5 v6 M21 5 v6 M27 5 v6 M33 5 v6 M15 37 v6 M21 37 v6 M27 37 v6 M33 37 v6
           M5 15 h6 M5 21 h6 M5 27 h6 M5 33 h6 M37 15 h6 M37 21 h6 M37 27 h6 M37 33 h6"
        stroke="#b8bcc0" stroke-width="3"/>
  <rect x="10" y="10" width="28" height="28" fill="#2b2b2b" stroke="#000000" stroke-width="1.5"/>
  <path d="M12 12 H36" stroke="#777777"/>
  <circle cx="15" cy="16" r="1.8" fill="#c0c0c0"/>
  <path d="M18 24 H31 M18 28 H27" stroke="#d0d0d0" stroke-width="2"/>)"},
    {Icon::NewBoard, GREEN_BOARD + R"(
  <path d="M35 1 L37.5 8 L45 8.5 L39 13 L41 20 L35 16 L29 20 L31 13 L25 8.5 L32.5 8 Z"
        fill="#ffe14a" stroke="#000000" stroke-width="1.2"/>)"},
    {Icon::Import, R"(
  <path d="M4 12 H17 L21 16 H42 V41 H4 Z" fill="#e6b93c" stroke="#000000" stroke-width="1.5"/>
  <path d="M4 41 L10 21 H46 L42 41 Z" fill="#ffd968" stroke="#000000" stroke-width="1.5"/>
  <path d="M26 2 V13 H32 L23 23 L14 13 H20 V2 Z" fill="#3fae49" stroke="#000000" stroke-width="1.3"/>)"},
    {Icon::Model, R"(
  <path d="M9 3 H31 L40 12 V45 H9 Z" fill="#ffffff" stroke="#000000" stroke-width="1.5"/>
  <path d="M31 3 V12 H40" fill="#d0d0d0" stroke="#000000" stroke-width="1.5"/>
  <path d="M16 21 L25 18 L33 26 M16 21 L25 28 L33 26 M16 34 L25 28 M16 34 L25 38 L33 26 M16 34 L25 18 M16 21 L25 38"
        stroke="#7a8aa0" stroke-width="1.2" fill="none"/>
  <circle cx="16" cy="21" r="3" fill="#2f7fd1" stroke="#000000"/>
  <circle cx="16" cy="34" r="3" fill="#2f7fd1" stroke="#000000"/>
  <circle cx="25" cy="18" r="3" fill="#e6b93c" stroke="#000000"/>
  <circle cx="25" cy="28" r="3" fill="#e6b93c" stroke="#000000"/>
  <circle cx="25" cy="38" r="3" fill="#e6b93c" stroke="#000000"/>
  <circle cx="33" cy="26" r="3" fill="#d8432e" stroke="#000000"/>)"},
    {Icon::Start, R"(
  <path d="M10 5 L41 24 L10 43 Z" fill="#2fb344" stroke="#000000" stroke-width="1.8"/>
  <path d="M13 11 L13 30" stroke="#a5ecb0" stroke-width="2.4"/>)"},
    {Icon::Stop, R"(
  <rect x="9" y="9" width="30" height="30" fill="#d8432e" stroke="#000000" stroke-width="1.8"/>
  <path d="M12 12 H34" stroke="#ffb3a6" stroke-width="2.4"/>)"},
    {Icon::Report, R"(
  <path d="M5 5 H39 L43 9 V43 H5 Z" fill="#2b4f9e" stroke="#000000" stroke-width="1.5"/>
  <rect x="13" y="5" width="21" height="13" fill="#c8ccd0" stroke="#000000"/>
  <rect x="26" y="7" width="5" height="9" fill="#2b4f9e" stroke="#000000" stroke-width="0.8"/>
  <rect x="11" y="24" width="26" height="19" fill="#ffffff" stroke="#000000"/>
  <path d="M14 29 H34 M14 33 H34 M14 37 H28" stroke="#8090a8" stroke-width="1.4"/>)"},
};

}

Fl_Image* icon(Icon name, int size) {
    static std::map<std::pair<Icon, int>, Fl_SVG_Image*> loaded;
    Fl_SVG_Image*& image = loaded[{name, size}];
    if (image == nullptr) {
        const std::string svg = OPENING + DRAWINGS.at(name) + "</svg>";
        image = new Fl_SVG_Image(nullptr, svg.c_str());
        image->scale(size, size);
    }
    return image;
}

}
