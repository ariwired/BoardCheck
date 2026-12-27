#include <algorithm>
#include <cstdlib>

#include <FL/fl_draw.H>

#include "gui/pages.hpp"

namespace boardcheck::gui {

namespace {

constexpr int LABEL_WIDTH = 60;
constexpr int LIGHT_SIZE = 14;
constexpr int VERDICT_HEIGHT = 30;
constexpr int CHECK_SPACING = 8;

int numberOr(const Fl_Int_Input& input, int fallback) {
    const int number = std::atoi(input.value());
    return number > 0 ? number : fallback;
}

}

/// The verdict at the top and one line per check, with a light in the color of its status.
class CheckList : public Fl_Widget {
public:
    CheckList(int x, int y, int width, int height) : Fl_Widget(x, y, width, height) {}

    void setReport(const Report* report) {
        message_ = "Escolha uma placa e um modelo e clique em Testar.";
        hasReport_ = report != nullptr;
        if (report) {
            checks_ = report->checks;
            verdict_ = report->verdict();
        }
        redraw();
    }

    void setMessage(const std::string& message) {
        message_ = message;
        hasReport_ = false;
        redraw();
    }

protected:
    void draw() override {
        fl_draw_box(FL_THIN_DOWN_BOX, x(), y(), w(), h(), FL_WHITE);
        if (!hasReport_) {
            fl_color(colors::MUTED);
            fl_font(FL_HELVETICA, TEXT_SIZE);
            fl_draw(message_.c_str(), x(), y(), w(), h(), FL_ALIGN_CENTER, nullptr, 0);
            return;
        }
        fl_push_clip(x() + 1, y() + 1, w() - 2, h() - 2);
        drawVerdict();
        int top = y() + VERDICT_HEIGHT + MARGIN;
        for (const Check& check : checks_) top = drawCheck(check, top);
        fl_pop_clip();
    }

private:
    void drawVerdict() const {
        fl_draw_box(FL_THIN_UP_BOX, x() + 1, y() + 1, w() - 2, VERDICT_HEIGHT,
                    statusColor(verdict_));
        fl_color(verdict_ == Status::Warning ? FL_BLACK : FL_WHITE);
        fl_font(FL_HELVETICA_BOLD, TEXT_SIZE + 3);
        fl_draw(verdictText(verdict_).c_str(), x() + MARGIN, y(), w(), VERDICT_HEIGHT + 2,
                FL_ALIGN_LEFT | FL_ALIGN_INSIDE, nullptr, 0);
    }

    /// Returns where the next one starts.
    int drawCheck(const Check& check, int top) const {
        const int textLeft = x() + MARGIN + LIGHT_SIZE + 8;
        const int textWidth = x() + w() - MARGIN - textLeft;
        drawLight(x() + MARGIN, top + 1, LIGHT_SIZE, statusColor(check.status));

        fl_color(FL_BLACK);
        fl_font(FL_HELVETICA_BOLD, TEXT_SIZE);
        const int lineHeight = fl_height();
        fl_draw(check.title.c_str(), textLeft, top + lineHeight - fl_descent());

        fl_font(FL_HELVETICA, TEXT_SIZE);
        int width = textWidth, height = 0;
        fl_measure(check.explanation.c_str(), width, height, 0);
        fl_draw(check.explanation.c_str(), textLeft, top + lineHeight, textWidth, height,
                FL_ALIGN_LEFT | FL_ALIGN_TOP | FL_ALIGN_WRAP, nullptr, 0);
        return top + lineHeight + height + CHECK_SPACING;
    }

    std::string message_;
    bool hasReport_ = false;
    std::vector<Check> checks_;
    Status verdict_ = Status::Ok;
};

TestPage::TestPage(const PageArea& area)
    : Fl_Group(area.x, area.y, area.width, area.height, "Teste") {
    const int left = area.x + MARGIN;
    const int width = area.width - 2 * MARGIN;
    int top = area.y + MARGIN;

    auto* modelBox = new GroupBox(left, top, width, 50, "Modelo");
    model_ =
        new ValueField(left + MARGIN, top + 21, LABEL_WIDTH, width - 2 * MARGIN - 90, "Arquivo");
    browse_ = new Fl_Button(left + width - MARGIN - 82, top + 19, 82, LINE_HEIGHT + 1, "Abrir...");
    modelBox->end();

    top += 58;
    auto* conditionsBox = new GroupBox(left, top, width, 78, "Condições");
    const int inputTop = top + 21;
    ram_ = new Fl_Choice(left + 90, inputTop, 90, LINE_HEIGHT, "Memória RAM");
    imageSize_ = new Fl_Int_Input(left + 300, inputTop, 60, LINE_HEIGHT, "Lado da imagem");
    imageSize_->value("224");
    imageSize_->tooltip("Em pixels. Vale para modelos que aceitam imagens de qualquer tamanho.");
    acceptedMilliseconds_ = new Fl_Int_Input(left + width - MARGIN - 70, inputTop, 70, LINE_HEIGHT,
                                             "Tempo máximo (ms)");
    acceptedMilliseconds_->value("1000");
    emulate_ = new Fl_Check_Button(left + MARGIN, top + 48, width - 2 * MARGIN, LINE_HEIGHT,
                                   "Emular o processador (precisa do Docker aberto)");
    conditionsBox->end();

    top += 86;
    const int resultHeight = area.y + area.height - MARGIN - top;
    auto* resultBox = new GroupBox(left, top, width, resultHeight, "Resultado");
    checks_ = new CheckList(left + MARGIN, top + 20, width - 2 * MARGIN, resultHeight - 30);
    resultBox->end();
    resultBox->resizable(checks_);

    resizable(resultBox);
    end();
}

void TestPage::showBoard(const Board& board) {
    const LinuxSpec* linuxSpec = board.linux();
    ram_->clear();
    ramOptionsMb_ = linuxSpec ? linuxSpec->ramOptionsMb : std::vector<int>{};
    for (const int megabytes : ramOptionsMb_) {
        ram_->add((std::to_string(megabytes) + " MB").c_str());
    }
    if (linuxSpec) ram_->value(0);

    for (Fl_Widget* onlyForLinux :
         {static_cast<Fl_Widget*>(ram_), static_cast<Fl_Widget*>(imageSize_),
          static_cast<Fl_Widget*>(emulate_)}) {
        linuxSpec ? onlyForLinux->activate() : onlyForLinux->deactivate();
    }
    ram_->redraw();
}

void TestPage::showModel(const std::string& path) { model_->setText(path); }

void TestPage::showReport(const Report* report) { checks_->setReport(report); }

void TestPage::showTesting() { checks_->setMessage("Testando..."); }

int TestPage::ramMb() const {
    if (ramOptionsMb_.empty()) return 0;
    return ramOptionsMb_[static_cast<std::size_t>(std::max(0, ram_->value()))];
}

int TestPage::imageSize() const { return numberOr(*imageSize_, 224); }

double TestPage::acceptedSeconds() const { return numberOr(*acceptedMilliseconds_, 1000) / 1e3; }

}
