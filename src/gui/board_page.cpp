#include "core/text.hpp"
#include "gui/pages.hpp"

namespace boardcheck::gui {

namespace {

constexpr int LABEL_WIDTH = 90;

std::string kilobytes(int amount) { return formatBytes(std::int64_t{amount} * 1024); }

std::string megabytesList(const std::vector<int>& options) {
    std::string text;
    for (const int megabytes : options) {
        if (!text.empty()) text += ", ";
        text += std::to_string(megabytes);
    }
    return text + " MB";
}

std::string describeReferences(const std::vector<Reference>& references) {
    std::string text;
    for (const Reference& reference : references) {
        if (!text.empty()) text += "; ";
        text += reference.model + " em " + formatSeconds(reference.milliseconds / 1e3);
    }
    return text;
}

}

BoardPage::BoardPage(const PageArea& area)
    : Fl_Group(area.x, area.y, area.width, area.height, "Placa") {
    const int left = area.x + MARGIN;
    const int width = area.width - 2 * MARGIN;
    const int fieldLeft = left + MARGIN;
    const int fieldWidth = width - 2 * MARGIN;
    const int half = fieldWidth / 2 - MARGIN / 2;
    const int rightHalf = fieldLeft + half + MARGIN;
    int top = area.y + MARGIN;

    auto* identity = new GroupBox(left, top, width, 94, "Identificação");
    name_ = new ValueField(fieldLeft, top + 20, LABEL_WIDTH, fieldWidth, "Nome");
    kind_ = new ValueField(fieldLeft, top + 42, LABEL_WIDTH, fieldWidth, "Tipo");
    processor_ = new ValueField(fieldLeft, top + 64, LABEL_WIDTH, fieldWidth, "Processador");
    identity->end();

    top += 102;
    auto* memory = new GroupBox(left, top, width, 94, "Memória");
    ram_ = new ValueField(fieldLeft, top + 20, LABEL_WIDTH, half, "RAM");
    flash_ = new ValueField(rightHalf, top + 20, LABEL_WIDTH, half, "Flash");
    reserved_ = new ValueField(fieldLeft, top + 42, LABEL_WIDTH, fieldWidth, "Já ocupada");
    extras_ = new ValueField(fieldLeft, top + 64, LABEL_WIDTH, fieldWidth, "Extras");
    memory->end();

    top += 102;
    auto* speed = new GroupBox(left, top, width, 94, "Medições de velocidade");
    method_ = new ValueField(fieldLeft, top + 20, LABEL_WIDTH, fieldWidth, "Método");
    source_ = new ValueField(fieldLeft, top + 42, LABEL_WIDTH, fieldWidth, "Fonte");
    references_ = new ValueField(fieldLeft, top + 64, LABEL_WIDTH, fieldWidth, "Detalhes");
    speed->end();

    resizable(nullptr);
    end();
}

void BoardPage::showBoard(const Board& board) {
    name_->setText(board.name);
    if (const LinuxSpec* spec = board.linux()) {
        kind_->setText("Placa com Linux, ARM de 64 bits");
        processor_->setText(spec->cpu);
        ram_->setText(megabytesList(spec->ramOptionsMb));
        flash_->setText("cartão SD ou SSD");
        reserved_->setText(std::to_string(spec->systemReservedMb) + " MB de RAM pelo sistema");
        extras_->setText("");
    } else {
        const MicrocontrollerSpec& chip = *board.microcontroller();
        kind_->setText("Microcontrolador, com TensorFlow Lite Micro");
        processor_->setText("não é emulado: o teste usa a mesma biblioteca do chip");
        ram_->setText(kilobytes(chip.ramKb));
        flash_->setText(kilobytes(chip.flashKb));
        reserved_->setText(kilobytes(chip.firmwareRamKb) + " de RAM e " +
                           kilobytes(chip.firmwareFlashKb) + " de flash pelo programa");
        std::string extras;
        if (chip.externalRamKb > 0) extras += "PSRAM de " + kilobytes(chip.externalRamKb) + "   ";
        if (chip.acceleratorScratchKb > 0) {
            extras += "rascunho de " + kilobytes(chip.acceleratorScratchKb) + "   ";
        }
        if (chip.activePowerMw) extras += formatDecimal(*chip.activePowerMw, 0) + " mW em uso";
        extras_->setText(extras);
    }

    if (!board.speed) {
        method_->setText("sem medições: rode o boardcheck-calibrate na placa");
        source_->setText("");
        references_->setText("");
        return;
    }
    source_->setText(speedSource(*board.speed));
    if (const CalibratedSpeed* calibrated = board.calibration()) {
        method_->setText("calibrada na própria placa");
        references_->setText("erro de até " + formatDecimal(calibrated->intervalFactor, 2) +
                             " vezes em " + std::to_string(calibrated->intervalNetworks) +
                             " redes de teste");
    } else {
        method_->setText("tempos publicados de modelos conhecidos");
        references_->setText(describeReferences(std::get<ReferenceSpeed>(*board.speed).references));
    }
}

}
