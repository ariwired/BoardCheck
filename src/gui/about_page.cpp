#include <FL/Fl_Box.H>
#include <FL/Fl_Text_Buffer.H>
#include <FL/Fl_Text_Display.H>

#include "gui/icons.hpp"
#include "gui/pages.hpp"

namespace boardcheck::gui {

namespace {

constexpr int LOGO_SIZE = 64;

constexpr const char* DESCRIPTION =
    "BoardCheck " BOARDCHECK_VERSION
    "\n"
    "Tests whether an AI model fits a board that you do not have at hand.\n"
    "Free software, MIT license.";

constexpr const char* REFERENCES =
    R"(Time predicted per operation, with a linear regression of nonnegative weights and few
training networks:
  Li, Paolieri and Golubchik. Inference latency prediction for CNNs on heterogeneous mobile
  devices and ML frameworks. Performance Evaluation, 2024.
  doi.org/10.1016/j.peva.2024.102429

Layers counted after the library fuses them, with their times added up:
  Zhang et al. nn-Meter: Towards Accurate Latency Prediction of Deep-Learning Model
  Inference on Diverse Edge Devices. MobiSys, 2021.
  doi.org/10.1145/3458864.3467882

Time range from the errors on networks left out of the fit:
  Angelopoulos and Bates. Conformal Prediction: A Gentle Introduction. Foundations and
  Trends in Machine Learning, 2023.
  doi.org/10.1561/2200000101

Working memory per layer, energy proportional to time, and the times of the STM32 boards:
  Banbury et al. MicroNets: Neural Network Architectures for Deploying TinyML
  Applications on Commodity Microcontrollers. MLSys, 2021.
  arxiv.org/abs/2010.11267

Persistent and reused memory on microcontrollers:
  David et al. TensorFlow Lite Micro: Embedded Machine Learning on TinyML Systems.
  MLSys, 2021.
  arxiv.org/abs/2010.08678

Repeating the measurement and using the median:
  Banbury et al. MLPerf Tiny Benchmark. 2021.
  arxiv.org/abs/2106.07597
)";

}

AboutPage::AboutPage(const PageArea& area)
    : Fl_Group(area.x, area.y, area.width, area.height, "About") {
    const int left = area.x + MARGIN;
    const int width = area.width - 2 * MARGIN;
    const int top = area.y + MARGIN;

    auto* logo = new Fl_Box(left + MARGIN, top, LOGO_SIZE, LOGO_SIZE);
    logo->image(icon(Icon::Logo, LOGO_SIZE));
    auto* description = new Fl_Box(left + LOGO_SIZE + 3 * MARGIN, top,
                                   width - LOGO_SIZE - 3 * MARGIN, LOGO_SIZE, DESCRIPTION);
    description->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    description->labelsize(TEXT_SIZE);

    const int boxTop = top + LOGO_SIZE + MARGIN;
    const int boxHeight = area.y + area.height - MARGIN - boxTop;
    auto* referencesBox = new GroupBox(left, boxTop, width, boxHeight, "Papers behind the method");
    auto* references =
        new Fl_Text_Display(left + MARGIN, boxTop + 20, width - 2 * MARGIN, boxHeight - 30);
    references->buffer(new Fl_Text_Buffer);
    references->buffer()->text(REFERENCES);
    references->textsize(TEXT_SIZE);
    references->box(FL_THIN_DOWN_BOX);
    referencesBox->end();
    referencesBox->resizable(references);

    resizable(referencesBox);
    end();
}

}
