#include <algorithm>
#include <optional>

#include <FL/fl_draw.H>

#include "core/text.hpp"
#include "gui/pages.hpp"

namespace boardcheck::gui {

namespace {

const Fl_Color RESERVED = fl_rgb_color(150, 150, 150);

constexpr int BAR_HEIGHT = 24;
constexpr int BAR_SPACING = 50;
constexpr int GRID_STEP = 16;

}

/// One bar per memory: what is already taken, what the model needs and what is left.
class MemoryBars : public Fl_Widget {
public:
    MemoryBars(int x, int y, int width, int height) : Fl_Widget(x, y, width, height) {}

    void setMemories(std::vector<MemoryUse> memories) {
        memories_ = std::move(memories);
        redraw();
    }

protected:
    void draw() override {
        fl_color(colors::FACE);
        fl_rectf(x(), y(), w(), h());
        int top = y();
        for (const MemoryUse& memory : memories_) {
            drawBar(memory, top);
            top += BAR_SPACING;
        }
        if (!memories_.empty()) drawLegend(y() + h() - LINE_HEIGHT + 4);
    }

private:
    /// A small model stays visible, and one that is too large does not leave the bar.
    void drawBar(const MemoryUse& memory, int top) const {
        fl_color(FL_BLACK);
        fl_font(FL_HELVETICA_BOLD, TEXT_SIZE);
        const std::string title = memory.name + ": " + formatBytes(memory.totalBytes);
        fl_draw(title.c_str(), x(), top + 13);

        const int barTop = top + 18;
        fl_draw_box(FL_DOWN_BOX, x(), barTop, w(), BAR_HEIGHT, FL_WHITE);
        const int insideWidth = w() - 4;
        const auto pixels = [&](std::int64_t bytes) {
            return static_cast<int>(insideWidth * static_cast<double>(bytes) /
                                    static_cast<double>(memory.totalBytes));
        };
        const int reservedWidth = pixels(memory.reservedBytes);
        const bool fits = memory.modelBytes <= memory.availableBytes();
        const int modelWidth =
            std::clamp(pixels(memory.modelBytes), 2, insideWidth - reservedWidth);
        fl_color(RESERVED);
        fl_rectf(x() + 2, barTop + 2, reservedWidth, BAR_HEIGHT - 4);
        fl_color(fits ? colors::MODEL : colors::PROBLEM);
        fl_rectf(x() + 2 + reservedWidth, barTop + 2, modelWidth, BAR_HEIGHT - 4);

        const std::string amount = "model: " + formatBytes(memory.modelBytes) + " of " +
                                   formatBytes(memory.availableBytes()) + " free";
        fl_color(FL_BLACK);
        fl_font(FL_HELVETICA, TEXT_SIZE);
        fl_draw(amount.c_str(), x(), top, w(), 16, FL_ALIGN_RIGHT, nullptr, 0);
    }

    void drawLegend(int top) const {
        int left = x();
        const std::pair<Fl_Color, const char*> entries[] = {
            {RESERVED, "already used"}, {colors::MODEL, "model"}, {FL_WHITE, "free"}};
        fl_font(FL_HELVETICA, TEXT_SIZE);
        for (const auto& [color, text] : entries) {
            fl_draw_box(FL_THIN_DOWN_BOX, left, top, 12, 12, color);
            fl_color(FL_BLACK);
            fl_draw(text, left + 17, top + 11);
            left += 17 + static_cast<int>(fl_width(text)) + 18;
        }
    }

    std::vector<MemoryUse> memories_;
};

/// Working memory layer by layer, like the graph of the old Windows Task Manager.
class LayerMemoryGraph : public Fl_Widget {
public:
    LayerMemoryGraph(int x, int y, int width, int height) : Fl_Widget(x, y, width, height) {}

    void setModel(const std::optional<ModelDescription>& model) {
        bytes_.clear();
        if (model) {
            for (const Layer& layer : model->layers) bytes_.push_back(layer.workingBytes());
        }
        redraw();
    }

protected:
    void draw() override {
        fl_draw_box(FL_DOWN_BOX, x(), y(), w(), h(), FL_BLACK);
        fl_push_clip(x() + 2, y() + 2, w() - 4, h() - 4);
        drawGrid();
        if (!bytes_.empty()) drawLayers();
        fl_pop_clip();
    }

private:
    void drawGrid() const {
        fl_color(colors::GRAPH_GRID);
        for (int column = x() + GRID_STEP; column < x() + w(); column += GRID_STEP) {
            fl_yxline(column, y(), y() + h());
        }
        for (int row = y() + h() - GRID_STEP; row > y(); row -= GRID_STEP) {
            fl_xyline(x(), row, x() + w());
        }
    }

    void drawLayers() const {
        const std::int64_t largest = std::max<std::int64_t>(std::ranges::max(bytes_), 1);
        const double step = static_cast<double>(w() - 4) / static_cast<double>(bytes_.size());
        const int bottom = y() + h() - 2;
        const int usableHeight = h() - 4 - LINE_HEIGHT;
        for (std::size_t index = 0; index < bytes_.size(); ++index) {
            const int left = x() + 2 + static_cast<int>(static_cast<double>(index) * step);
            const int right = x() + 2 + static_cast<int>(static_cast<double>(index + 1) * step);
            const int height =
                static_cast<int>(static_cast<double>(usableHeight) *
                                 static_cast<double>(bytes_[index]) / static_cast<double>(largest));
            fl_color(bytes_[index] == largest ? colors::PROBLEM : colors::GRAPH);
            fl_rectf(left, bottom - height, std::max(1, right - left - 1), height);
        }
        fl_color(colors::GRAPH);
        fl_font(FL_HELVETICA, TEXT_SIZE);
        const std::string peak = "peak: " + formatBytes(largest);
        fl_draw(peak.c_str(), x() + 8, y() + 16);
    }

    std::vector<std::int64_t> bytes_;
};

MemoryPage::MemoryPage(const PageArea& area)
    : Fl_Group(area.x, area.y, area.width, area.height, "Memory") {
    const int left = area.x + MARGIN;
    const int width = area.width - 2 * MARGIN;
    const int top = area.y + MARGIN;

    auto* barsBox = new GroupBox(left, top, width, 152, "The board's memories");
    bars_ = new MemoryBars(left + MARGIN, top + 20, width - 2 * MARGIN, 124);
    barsBox->end();

    const int graphTop = top + 162;
    const int graphHeight = area.y + area.height - MARGIN - graphTop;
    auto* graphBox =
        new GroupBox(left, graphTop, width, graphHeight, "Working memory, layer by layer");
    graph_ =
        new LayerMemoryGraph(left + MARGIN, graphTop + 20, width - 2 * MARGIN, graphHeight - 56);
    heaviest_ = new ValueField(left + MARGIN, graphTop + graphHeight - 30, 90, width - 2 * MARGIN,
                               "Heaviest");
    graphBox->end();
    graphBox->resizable(graph_);

    resizable(graphBox);
    end();
}

void MemoryPage::showReport(const Report* report) {
    bars_->setMemories(report ? report->memories : std::vector<MemoryUse>{});
    graph_->setModel(report ? report->model : std::nullopt);

    const Layer* heaviest = report && report->model ? report->model->heaviestLayer() : nullptr;
    heaviest_->setText(heaviest ? heaviest->operation + ", output " +
                                      formatShape(heaviest->outputShape) + ", " +
                                      formatBytes(heaviest->workingBytes())
                                : "");
}

}
