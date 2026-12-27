#include "gui/new_board_dialog.hpp"

#include <cstdlib>

#include <FL/Fl.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Int_Input.H>
#include <FL/Fl_Return_Button.H>
#include <FL/fl_ask.H>

#include "gui/theme.hpp"

namespace boardcheck::gui {

namespace {

constexpr int WIDTH = 420;
constexpr int HEIGHT = 330;
constexpr int LABEL_WIDTH = 190;
constexpr const char* SUGGESTED_CPU = "cortex-a72";

class NewBoardDialog : public Fl_Double_Window {
public:
    NewBoardDialog() : Fl_Double_Window(WIDTH, HEIGHT, "Nova placa") {
        const int width = WIDTH - 2 * MARGIN;
        auto* identity = new GroupBox(MARGIN, MARGIN, width, 78, "Placa");
        name_ = new Fl_Input(LABEL_WIDTH, 30, 210, LINE_HEIGHT, "Nome");
        kind_ = new Fl_Choice(LABEL_WIDTH, 56, 210, LINE_HEIGHT, "Tipo");
        kind_->add("Linux, ARM de 64 bits");
        kind_->add("Microcontrolador");
        kind_->value(0);
        identity->end();

        const int top = 96;
        linuxFields_ = new GroupBox(MARGIN, top, width, 184, "Placa com Linux");
        cpu_ = new Fl_Choice(LABEL_WIDTH, top + 22, 210, LINE_HEIGHT, "Processador");
        for (const EmulatedCpu& cpu : EMULATED_CPUS) cpu_->add(cpu.name);
        cpu_->value(cpu_->find_index(SUGGESTED_CPU));
        linuxRam_ = addNumber(top + 48, "RAM (MB)", "4096");
        linuxReserved_ = addNumber(top + 74, "RAM usada pelo sistema (MB)", "512");
        linuxFields_->end();

        chipFields_ = new GroupBox(MARGIN, top, width, 184, "Microcontrolador");
        flash_ = addNumber(top + 22, "Flash (KB)", "4096");
        firmwareFlash_ = addNumber(top + 48, "Flash usada pelo programa (KB)", "1024");
        ram_ = addNumber(top + 74, "RAM (KB)", "320");
        firmwareRam_ = addNumber(top + 100, "RAM usada pelo programa (KB)", "160");
        externalRam_ = addNumber(top + 126, "PSRAM, se houver (KB)", "0");
        chipFields_->end();
        chipFields_->hide();

        auto* create = new Fl_Return_Button(WIDTH - 210, HEIGHT - 36, 95, 26, "Criar");
        auto* cancel = new Fl_Button(WIDTH - 105, HEIGHT - 36, 95, 26, "Cancelar");
        onEvent(*kind_, [this] { showFieldsOfKind(); });
        onEvent(*create, [this] { finish(); });
        onEvent(*cancel, [this] { hide(); });
        end();
        set_modal();
    }

    const std::optional<Board>& board() const { return board_; }

private:
    static Fl_Int_Input* addNumber(int y, const char* label, const char* initialValue) {
        auto* input = new Fl_Int_Input(LABEL_WIDTH, y, 80, LINE_HEIGHT, label);
        input->value(initialValue);
        return input;
    }

    static int number(const Fl_Int_Input* input) { return std::atoi(input->value()); }

    void showFieldsOfKind() {
        const bool isLinux = kind_->value() == 0;
        isLinux ? linuxFields_->show() : linuxFields_->hide();
        isLinux ? chipFields_->hide() : chipFields_->show();
    }

    /// Writes and reads the config, so that the rules of an imported file apply here too.
    void finish() {
        Board board;
        board.name = name_->value();
        if (kind_->value() == 0) {
            board.spec = LinuxSpec{EMULATED_CPUS[static_cast<std::size_t>(cpu_->value())].name,
                                   {number(linuxRam_)},
                                   number(linuxReserved_)};
        } else {
            MicrocontrollerSpec spec;
            spec.flashKb = number(flash_);
            spec.firmwareFlashKb = number(firmwareFlash_);
            spec.ramKb = number(ram_);
            spec.firmwareRamKb = number(firmwareRam_);
            spec.externalRamKb = number(externalRam_);
            board.spec = spec;
        }
        try {
            board_ = parseBoard(writeBoard(board));
            hide();
        } catch (const BoardConfigError& error) {
            fl_alert("Confira os valores.\n%s", error.what());
        }
    }

    Fl_Input* name_;
    Fl_Choice* kind_;
    GroupBox* linuxFields_;
    Fl_Choice* cpu_;
    Fl_Int_Input* linuxRam_;
    Fl_Int_Input* linuxReserved_;
    GroupBox* chipFields_;
    Fl_Int_Input* flash_;
    Fl_Int_Input* firmwareFlash_;
    Fl_Int_Input* ram_;
    Fl_Int_Input* firmwareRam_;
    Fl_Int_Input* externalRam_;
    std::optional<Board> board_;
};

}

std::optional<Board> askForNewBoard() {
    NewBoardDialog dialog;
    if (const Fl_Window* parent = Fl::first_window()) {
        dialog.position(parent->x() + (parent->w() - WIDTH) / 2,
                        parent->y() + (parent->h() - HEIGHT) / 2);
    }
    dialog.show();
    while (dialog.shown()) Fl::wait();
    return dialog.board();
}

}
