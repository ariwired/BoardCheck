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
        text += reference.model + " in " + formatSeconds(reference.milliseconds / 1e3);
    }
    return text;
}

}

BoardPage::BoardPage(const PageArea& area)
    : Fl_Group(area.x, area.y, area.width, area.height, "Board") {
    const int left = area.x + MARGIN;
    const int width = area.width - 2 * MARGIN;
    const int fieldLeft = left + MARGIN;
    const int fieldWidth = width - 2 * MARGIN;
    const int half = fieldWidth / 2 - MARGIN / 2;
    const int rightHalf = fieldLeft + half + MARGIN;
    int top = area.y + MARGIN;

    auto* identity = new GroupBox(left, top, width, 94, "Identification");
    name_ = new ValueField(fieldLeft, top + 20, LABEL_WIDTH, fieldWidth, "Name");
    kind_ = new ValueField(fieldLeft, top + 42, LABEL_WIDTH, fieldWidth, "Kind");
    processor_ = new ValueField(fieldLeft, top + 64, LABEL_WIDTH, fieldWidth, "Processor");
    identity->end();

    top += 102;
    auto* memory = new GroupBox(left, top, width, 94, "Memory");
    ram_ = new ValueField(fieldLeft, top + 20, LABEL_WIDTH, half, "RAM");
    flash_ = new ValueField(rightHalf, top + 20, LABEL_WIDTH, half, "Flash");
    reserved_ = new ValueField(fieldLeft, top + 42, LABEL_WIDTH, fieldWidth, "Already used");
    extras_ = new ValueField(fieldLeft, top + 64, LABEL_WIDTH, fieldWidth, "Extras");
    memory->end();

    top += 102;
    auto* speed = new GroupBox(left, top, width, 94, "Speed measurements");
    method_ = new ValueField(fieldLeft, top + 20, LABEL_WIDTH, fieldWidth, "Method");
    source_ = new ValueField(fieldLeft, top + 42, LABEL_WIDTH, fieldWidth, "Source");
    references_ = new ValueField(fieldLeft, top + 64, LABEL_WIDTH, fieldWidth, "Details");
    speed->end();

    resizable(nullptr);
    end();
}

void BoardPage::showBoard(const Board& board) {
    name_->setText(board.name);
    if (const LinuxSpec* spec = board.linux()) {
        kind_->setText("Board with Linux, 64-bit ARM");
        processor_->setText(spec->cpu);
        ram_->setText(megabytesList(spec->ramOptionsMb));
        flash_->setText("SD card or SSD");
        reserved_->setText(std::to_string(spec->systemReservedMb) + " MB of RAM by the system");
        extras_->setText("");
    } else {
        const MicrocontrollerSpec& chip = *board.microcontroller();
        kind_->setText("Microcontroller, with TensorFlow Lite Micro");
        processor_->setText("not emulated: the test uses the same library as the chip");
        ram_->setText(kilobytes(chip.ramKb));
        flash_->setText(kilobytes(chip.flashKb));
        reserved_->setText(kilobytes(chip.firmwareRamKb) + " of RAM and " +
                           kilobytes(chip.firmwareFlashKb) + " of flash by the program");
        std::string extras;
        if (chip.externalRamKb > 0) extras += "PSRAM: " + kilobytes(chip.externalRamKb) + "   ";
        if (chip.acceleratorScratchKb > 0) {
            extras += "scratch: " + kilobytes(chip.acceleratorScratchKb) + "   ";
        }
        if (chip.activePowerMw) extras += formatDecimal(*chip.activePowerMw, 0) + " mW in use";
        extras_->setText(extras);
    }

    if (!board.speed) {
        method_->setText("no measurements: run boardcheck-calibrate on the board");
        source_->setText("");
        references_->setText("");
        return;
    }
    source_->setText(speedSource(*board.speed));
    if (const CalibratedSpeed* calibrated = board.calibration()) {
        method_->setText("calibrated on the board itself");
        references_->setText("error of up to " + formatDecimal(calibrated->intervalFactor, 2) +
                             " times on " + std::to_string(calibrated->intervalNetworks) +
                             " test networks");
    } else {
        method_->setText("published times of known models");
        references_->setText(describeReferences(std::get<ReferenceSpeed>(*board.speed).references));
    }
}

}
