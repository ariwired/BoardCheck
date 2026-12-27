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
    "Testa se um modelo de IA embarca em uma placa que você não tem em mãos.\n"
    "Software livre, licença MIT.";

constexpr const char* REFERENCES =
    R"(Previsão de tempo por operação, com regressão linear de pesos não negativos e poucas
redes de treino:
  Li, Paolieri e Golubchik. Inference latency prediction for CNNs on heterogeneous mobile
  devices and ML frameworks. Performance Evaluation, 2024.
  doi.org/10.1016/j.peva.2024.102429

Camadas contadas depois da fusão que a biblioteca faz, com os tempos somados:
  Zhang et al. nn-Meter: Towards Accurate Latency Prediction of Deep-Learning Model
  Inference on Diverse Edge Devices. MobiSys, 2021.
  doi.org/10.1145/3458864.3467882

Faixa de tempo a partir dos erros em redes que não entraram no ajuste:
  Angelopoulos e Bates. Conformal Prediction: A Gentle Introduction. Foundations and
  Trends in Machine Learning, 2023.
  doi.org/10.1561/2200000101

Memória de trabalho por camada, energia proporcional ao tempo e tempos dos STM32:
  Banbury et al. MicroNets: Neural Network Architectures for Deploying TinyML
  Applications on Commodity Microcontrollers. MLSys, 2021.
  arxiv.org/abs/2010.11267

Memória persistente e reaproveitada em microcontroladores:
  David et al. TensorFlow Lite Micro: Embedded Machine Learning on TinyML Systems.
  MLSys, 2021.
  arxiv.org/abs/2010.08678

Repetições e mediana ao cronometrar:
  Banbury et al. MLPerf Tiny Benchmark. 2021.
  arxiv.org/abs/2106.07597
)";

}

AboutPage::AboutPage(const PageArea& area)
    : Fl_Group(area.x, area.y, area.width, area.height, "Sobre") {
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
    auto* referencesBox =
        new GroupBox(left, boxTop, width, boxHeight, "Artigos em que o método se apoia");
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
