#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <optional>

#include <FL/fl_draw.H>

#include "core/text.hpp"
#include "gui/pages.hpp"

namespace boardcheck::gui {

namespace {

constexpr int LABEL_WIDTH = 90;
constexpr int SHARE_ROW_HEIGHT = 20;
constexpr double SMALLEST_SHOWN_SHARE = 0.005;

/// The ruler goes from 1 ms to 100 s, in log scale: each mark is 10 times the previous one.
constexpr double RULER_START_SECONDS = 1e-3;
constexpr int RULER_DECADES = 5;

}

/// The predicted range and the user's limit on a time ruler.
class TimeRuler : public Fl_Widget {
public:
    TimeRuler(int x, int y, int width, int height) : Fl_Widget(x, y, width, height) {}

    void setEstimate(const std::optional<TimeEstimate>& time, double acceptedSeconds) {
        time_ = time;
        acceptedSeconds_ = acceptedSeconds;
        redraw();
    }

protected:
    void draw() override {
        fl_color(colors::FACE);
        fl_rectf(x(), y(), w(), h());
        const int barTop = y() + 18;
        const int barHeight = 18;
        fl_draw_box(FL_DOWN_BOX, x(), barTop, w(), barHeight, FL_WHITE);
        drawMarks(barTop + barHeight);
        if (!time_) return;

        const int left = position(time_->fastestSeconds);
        const int right = position(time_->slowestSeconds);
        fl_draw_box(FL_THIN_UP_BOX, left, barTop + 2, std::max(4, right - left), barHeight - 4,
                    fl_rgb_color(120, 170, 225));
        fl_color(colors::NAVY);
        fl_rectf(position(time_->expectedSeconds) - 1, barTop + 2, 3, barHeight - 4);

        const int limit = position(acceptedSeconds_);
        fl_color(colors::PROBLEM);
        fl_rectf(limit - 1, y() + 14, 2, barHeight + 8);
        fl_font(FL_HELVETICA, TEXT_SIZE);
        const std::string text = "limite: " + formatSeconds(acceptedSeconds_);
        const int textWidth = static_cast<int>(fl_width(text.c_str()));
        fl_draw(text.c_str(), std::clamp(limit - textWidth / 2, x(), x() + w() - textWidth),
                y() + 11);
    }

private:
    int position(double seconds) const {
        const double decades = std::log10(seconds / RULER_START_SECONDS) / RULER_DECADES;
        return x() + 2 + static_cast<int>(std::clamp(decades, 0.0, 1.0) * (w() - 4));
    }

    void drawMarks(int top) const {
        fl_font(FL_HELVETICA, TEXT_SIZE - 1);
        for (int decade = 0; decade <= RULER_DECADES; ++decade) {
            const double seconds = RULER_START_SECONDS * std::pow(10, decade);
            const std::string text = seconds < 1
                                         ? std::to_string(std::lround(seconds * 1e3)) + " ms"
                                         : std::to_string(std::lround(seconds)) + " s";
            const int mark = position(seconds);
            const int textWidth = static_cast<int>(fl_width(text.c_str()));
            fl_color(FL_BLACK);
            fl_yxline(mark, top, top + 4);
            fl_draw(text.c_str(), std::clamp(mark - textWidth / 2, x(), x() + w() - textWidth),
                    top + 16);
        }
    }

    std::optional<TimeEstimate> time_;
    double acceptedSeconds_ = 1;
};

/// How much each kind of operation weighs in the total.
class KernelShares : public Fl_Widget {
public:
    KernelShares(int x, int y, int width, int height) : Fl_Widget(x, y, width, height) {}

    /// With a calibrated board, the shares are of time; without calibration, of operations.
    void setModel(const std::optional<ModelDescription>& model, const CalibratedSpeed* speed) {
        shares_.clear();
        if (model) {
            std::map<KernelType, double> amounts;
            double total = 0;
            for (const Layer& layer : model->layers) {
                const double amount =
                    speed ? speed->layerSeconds(layer) : static_cast<double>(layer.macs);
                amounts[layer.kernel] += amount;
                total += amount;
            }
            for (const auto& [kernel, amount] : amounts) {
                if (total > 0) shares_.push_back({kernelLabel(kernel), amount / total});
            }
            std::ranges::sort(shares_, std::greater<>(), &Share::fraction);
        }
        redraw();
    }

protected:
    void draw() override {
        fl_color(colors::FACE);
        fl_rectf(x(), y(), w(), h());
        fl_font(FL_HELVETICA, TEXT_SIZE);
        const int barLeft = x() + 110;
        const int barWidth = w() - 110 - 48;
        int top = y();
        for (const Share& share : shares_) {
            if (share.fraction < SMALLEST_SHOWN_SHARE) continue;
            fl_color(FL_BLACK);
            fl_draw(share.label.c_str(), x(), top + 13);
            fl_draw_box(FL_THIN_DOWN_BOX, barLeft, top + 1, barWidth, 14, FL_WHITE);
            fl_color(colors::MODEL);
            fl_rectf(barLeft + 1, top + 2,
                     std::max(1, static_cast<int>(share.fraction * (barWidth - 2))), 12);
            fl_color(FL_BLACK);
            const std::string percent = formatDecimal(share.fraction * 100, 0) + "%";
            fl_draw(percent.c_str(), barLeft + barWidth + 8, top + 13);
            top += SHARE_ROW_HEIGHT;
        }
    }

private:
    struct Share {
        std::string label;
        double fraction;
    };
    std::vector<Share> shares_;
};

SpeedPage::SpeedPage(const PageArea& area)
    : Fl_Group(area.x, area.y, area.width, area.height, "Velocidade") {
    const int left = area.x + MARGIN;
    const int width = area.width - 2 * MARGIN;
    const int fieldLeft = left + MARGIN;
    const int fieldWidth = width - 2 * MARGIN;
    const int half = fieldWidth / 2 - MARGIN / 2;
    const int rightHalf = fieldLeft + half + MARGIN;
    int top = area.y + MARGIN;

    auto* prediction = new GroupBox(left, top, width, 116, "Previsão por imagem");
    expected_ = new ValueField(fieldLeft, top + 20, LABEL_WIDTH, half, "Mais provável");
    perSecond_ = new ValueField(rightHalf, top + 20, LABEL_WIDTH, half, "Por segundo");
    fastest_ = new ValueField(fieldLeft, top + 42, LABEL_WIDTH, half, "Mínimo previsto");
    slowest_ = new ValueField(rightHalf, top + 42, LABEL_WIDTH, half, "Máximo previsto");
    energy_ = new ValueField(fieldLeft, top + 64, LABEL_WIDTH, half, "Energia");
    basis_ = new ValueField(fieldLeft, top + 86, LABEL_WIDTH, fieldWidth, "Confiança");
    prediction->end();

    top += 124;
    auto* rulerBox = new GroupBox(left, top, width, 84, "Régua (cada marca é 10 vezes a anterior)");
    ruler_ = new TimeRuler(fieldLeft, top + 20, fieldWidth, 58);
    rulerBox->end();

    top += 92;
    auto* sharesBox =
        new GroupBox(left, top, width, area.y + area.height - MARGIN - top, "Onde está o trabalho");
    shares_ = new KernelShares(fieldLeft, top + 20, fieldWidth, 6 * SHARE_ROW_HEIGHT);
    sharesBox->end();
    sharesBox->resizable(nullptr);

    resizable(nullptr);
    end();
}

void SpeedPage::showReport(const Report* report, const Board& board, double acceptedSeconds) {
    const std::optional<TimeEstimate> time = report ? report->time : std::nullopt;
    expected_->setText(time ? formatSeconds(time->expectedSeconds) : "");
    perSecond_->setText(time ? formatDecimal(1 / time->expectedSeconds, 1) + " imagens" : "");
    fastest_->setText(time ? formatSeconds(time->fastestSeconds) : "");
    slowest_->setText(time ? formatSeconds(time->slowestSeconds) : "");
    energy_->setText(report && report->energyMillijoules
                         ? formatDecimal(*report->energyMillijoules, 1) + " mJ"
                         : "");
    basis_->setText(time ? time->basis : "");
    ruler_->setEstimate(time, acceptedSeconds);
    shares_->setModel(report ? report->model : std::nullopt, board.calibration());
}

}
