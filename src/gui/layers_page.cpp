#include <array>

#include <FL/Fl_Table_Row.H>
#include <FL/fl_draw.H>

#include "core/text.hpp"
#include "gui/pages.hpp"

namespace boardcheck::gui {

namespace {

constexpr int LABEL_WIDTH = 60;

struct Column {
    const char* title;
    int width;
    Fl_Align align;
};
constexpr std::array COLUMNS{
    Column{"#", 32, FL_ALIGN_RIGHT},       Column{"Operação", 152, FL_ALIGN_LEFT},
    Column{"Tipo", 108, FL_ALIGN_LEFT},    Column{"Contas", 84, FL_ALIGN_RIGHT},
    Column{"Memória", 66, FL_ALIGN_RIGHT}, Column{"Tempo", 58, FL_ALIGN_RIGHT},
    Column{"Saída", 112, FL_ALIGN_LEFT},
};

}

/// The box is only a frame: the table draws it last, and a filled one would hide the scroll bar.
class LayerTable : public Fl_Table_Row {
public:
    LayerTable(int x, int y, int width, int height) : Fl_Table_Row(x, y, width, height) {
        type(SELECT_SINGLE);
        box(FL_THIN_DOWN_FRAME);
        color(FL_WHITE);
        selection_color(colors::NAVY);
        cols(static_cast<int>(COLUMNS.size()));
        for (std::size_t column = 0; column < COLUMNS.size(); ++column) {
            col_width(static_cast<int>(column), COLUMNS[column].width);
        }
        col_header(1);
        col_header_height(LINE_HEIGHT - 2);
        col_resize(1);
        end();
    }

    void setLayers(const std::vector<Layer>& layers, const CalibratedSpeed* speed) {
        texts_.clear();
        for (const Layer& layer : layers) {
            texts_.push_back({
                std::to_string(texts_.size() + 1),
                layer.operation,
                kernelLabel(layer.kernel),
                layer.macs > 0 ? formatMacs(layer.macs) : "-",
                formatBytes(layer.workingBytes()),
                speed ? formatSeconds(speed->layerSeconds(layer)) : "-",
                formatShape(layer.outputShape),
            });
        }
        rows(static_cast<int>(texts_.size()));
        row_height_all(LINE_HEIGHT - 4);
        row_position(0);
        redraw();
    }

protected:
    void draw_cell(TableContext context, int row, int column, int x, int y, int width,
                   int height) override {
        if (context == CONTEXT_COL_HEADER) {
            fl_draw_box(FL_THIN_UP_BOX, x, y, width, height, colors::FACE);
            drawText(COLUMNS[static_cast<std::size_t>(column)].title, FL_BLACK, column, x, y, width,
                     height);
        }
        if (context == CONTEXT_CELL) {
            const bool isSelected = row_selected(row) != 0;
            const Fl_Color stripe = row % 2 == 0 ? FL_WHITE : fl_rgb_color(244, 242, 234);
            fl_color(isSelected ? colors::NAVY : stripe);
            fl_rectf(x, y, width, height);
            const auto& cells = texts_[static_cast<std::size_t>(row)];
            drawText(cells[static_cast<std::size_t>(column)], isSelected ? FL_WHITE : FL_BLACK,
                     column, x, y, width, height);
        }
    }

private:
    static void drawText(const std::string& text, Fl_Color color, int column, int x, int y,
                         int width, int height) {
        fl_push_clip(x, y, width, height);
        fl_color(color);
        fl_font(FL_HELVETICA, TEXT_SIZE);
        fl_draw(text.c_str(), x + 4, y, width - 8, height,
                COLUMNS[static_cast<std::size_t>(column)].align, nullptr, 0);
        fl_pop_clip();
    }

    std::vector<std::array<std::string, COLUMNS.size()>> texts_;
};

LayersPage::LayersPage(const PageArea& area)
    : Fl_Group(area.x, area.y, area.width, area.height, "Camadas") {
    const int left = area.x + MARGIN;
    const int width = area.width - 2 * MARGIN;
    const int third = (width - 4 * MARGIN) / 3;
    const int top = area.y + MARGIN;

    auto* summary = new GroupBox(left, top, width, 50, "Modelo");
    input_ = new ValueField(left + MARGIN, top + 20, LABEL_WIDTH, third, "Entrada");
    macs_ = new ValueField(left + 2 * MARGIN + third, top + 20, LABEL_WIDTH, third, "Contas");
    weights_ = new ValueField(left + 3 * MARGIN + 2 * third, top + 20, LABEL_WIDTH, third, "Pesos");
    summary->end();

    table_ = new LayerTable(left, top + 60, width, area.height - 60 - 2 * MARGIN);
    resizable(table_);
    end();
}

void LayersPage::showReport(const Report* report, const Board& board) {
    const bool hasModel = report && report->model;
    const ModelDescription model = hasModel ? *report->model : ModelDescription{};
    input_->setText(model.inputShapes.empty() ? "" : formatShape(model.inputShapes.front()));
    macs_->setText(hasModel ? formatMacs(model.macs()) : "");
    weights_->setText(hasModel ? formatBytes(model.weightBytes()) : "");
    table_->setLayers(model.layers, board.calibration());
}

}
