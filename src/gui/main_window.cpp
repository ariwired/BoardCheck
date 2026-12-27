#include "gui/main_window.hpp"

#include <algorithm>
#include <fstream>
#include <functional>
#include <memory>

#include <FL/Fl.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/Fl_Native_File_Chooser.H>
#include <FL/Fl_SVG_Image.H>
#include <FL/Fl_Tabs.H>
#include <FL/fl_ask.H>

#include "core/text.hpp"
#include "gui/icons.hpp"
#include "gui/new_board_dialog.hpp"

namespace boardcheck::gui {

namespace {

constexpr int WIDTH = 900;
constexpr int HEIGHT = 660;
constexpr int MENU_HEIGHT = 24;
constexpr int TOOLBAR_HEIGHT = 66;
constexpr int STATUS_HEIGHT = 24;
constexpr int LIST_WIDTH = 230;
constexpr int TOOL_WIDTH = 74;
constexpr int TOOL_ICON_SIZE = 32;
constexpr int WINDOW_ICON_SIZE = 48;
constexpr int PROGRESS_WIDTH = 180;
constexpr double ANIMATION_SECONDS = 0.05;

std::optional<std::filesystem::path> askForFile(Fl_Native_File_Chooser::Type type,
                                                const char* title, const char* filter,
                                                const char* suggestedName = nullptr) {
    Fl_Native_File_Chooser chooser(type);
    chooser.title(title);
    chooser.filter(filter);
    chooser.options(Fl_Native_File_Chooser::SAVEAS_CONFIRM);
    if (suggestedName) chooser.preset_file(suggestedName);
    if (chooser.show() != 0) return std::nullopt;
    return pathFromUtf8(chooser.filename());
}

/// The logo turned from a drawing into pixels, which is what the taskbar needs.
Fl_RGB_Image* windowIcon() {
    auto* logo = static_cast<Fl_SVG_Image*>(icon(Icon::Logo, WINDOW_ICON_SIZE));
    logo->normalize();
    return logo;
}

/// Runs a function on the window's thread, the only one allowed to use FLTK.
void runOnWindowThread(std::function<void()> action) {
    Fl::awake(
        [](void* stored) {
            const std::unique_ptr<std::function<void()>> action(
                static_cast<std::function<void()>*>(stored));
            (*action)();
        },
        new std::function<void()>(std::move(action)));
}

/// Loops while the test runs: there is no way to know how much is left.
void animateProgress(void* widget) {
    auto* progress = static_cast<Fl_Progress*>(widget);
    const float next = progress->value() + 2;
    progress->value(next > progress->maximum() ? 0 : next);
    Fl::repeat_timeout(ANIMATION_SECONDS, animateProgress, widget);
}

/// Dragging a file delivers its path as text; on Linux, as a "file://" address.
std::string droppedPath(std::string text) {
    text = text.substr(0, text.find_first_of("\r\n"));
    const std::string prefix = "file://";
    if (text.starts_with(prefix)) {
        text = text.substr(prefix.size());
        fl_decode_uri(text.data());
        text.resize(std::char_traits<char>::length(text.c_str()));
    }
    return text;
}

}

MainWindow::MainWindow(std::filesystem::path programFolder)
    : Fl_Double_Window(WIDTH, HEIGHT, "BoardCheck"), programFolder_(std::move(programFolder)) {
    buildMenu(0);
    buildToolbar(MENU_HEIGHT);

    const int contentTop = MENU_HEIGHT + TOOLBAR_HEIGHT;
    const int contentHeight = HEIGHT - contentTop - STATUS_HEIGHT;
    boardList_ = new BoardList(4, contentTop + 4, LIST_WIDTH, contentHeight - 8);
    onEvent(*boardList_, [this] { showSelectedBoard(); });

    buildPages({LIST_WIDTH + 8, contentTop + 4, WIDTH - LIST_WIDTH - 12, contentHeight - 8});
    buildStatusBar(HEIGHT - STATUS_HEIGHT);
    end();

    size_range(WIDTH, HEIGHT);
    Fl_Double_Window::icon(windowIcon());
    reloadBoards();
}

void MainWindow::buildMenu(int top) {
    auto* menu = new Fl_Menu_Bar(0, top, WIDTH, MENU_HEIGHT);
    menu->box(FL_FLAT_BOX);
    menu->textsize(TEXT_SIZE);
    const auto addItem = [&](const char* path, int shortcut, void (MainWindow::*action)(),
                             int flags = 0) {
        auto run = [this, action] {
            if (!isTesting() || action == &MainWindow::stopTest) (this->*action)();
        };
        using Action = decltype(run);
        menu->add(
            path, shortcut, [](Fl_Widget*, void* stored) { (*static_cast<Action*>(stored))(); },
            new Action(run), flags);
    };
    addItem("&Arquivo/&Abrir modelo...", FL_COMMAND + 'o', &MainWindow::chooseModel);
    addItem("&Arquivo/&Salvar relatório...", FL_COMMAND + 's', &MainWindow::saveReport,
            FL_MENU_DIVIDER);
    menu->add(
        "&Arquivo/Sai&r", FL_COMMAND + 'q',
        [](Fl_Widget*, void* window) { static_cast<MainWindow*>(window)->hide(); }, this);
    addItem("&Placa/&Nova...", FL_COMMAND + 'n', &MainWindow::createBoard);
    addItem("&Placa/&Importar config...", FL_COMMAND + 'i', &MainWindow::chooseBoardFile,
            FL_MENU_DIVIDER);
    addItem("&Placa/&Remover", 0, &MainWindow::removeSelectedBoard);
    addItem("&Teste/&Testar", FL_F + 5, &MainWindow::startTest);
    addItem("&Teste/&Parar", FL_Escape, &MainWindow::stopTest);
}

void MainWindow::buildToolbar(int top) {
    auto* toolbar = new Fl_Group(0, top, WIDTH, TOOLBAR_HEIGHT);
    toolbar->box(FL_THIN_UP_BOX);
    int left = 6;
    const auto addTool = [&](Icon picture, const char* label, const char* tip) {
        auto* button = new Fl_Button(left, top + 4, TOOL_WIDTH, TOOLBAR_HEIGHT - 8, label);
        button->image(gui::icon(picture, TOOL_ICON_SIZE));
        button->align(FL_ALIGN_IMAGE_OVER_TEXT);
        button->box(FL_FLAT_BOX);
        button->down_box(FL_THIN_DOWN_BOX);
        button->labelsize(TEXT_SIZE);
        button->tooltip(tip);
        left += TOOL_WIDTH + 2;
        return button;
    };
    const auto whenIdle = [this](void (MainWindow::*action)()) {
        return [this, action] {
            if (!isTesting()) (this->*action)();
        };
    };
    onEvent(*addTool(Icon::NewBoard, "Nova", "Descreve uma placa nova"),
            whenIdle(&MainWindow::createBoard));
    onEvent(*addTool(Icon::Import, "Importar", "Importa a config de uma placa (.yaml)"),
            whenIdle(&MainWindow::chooseBoardFile));
    left += MARGIN;
    onEvent(*addTool(Icon::Model, "Modelo", "Abre um modelo .onnx ou .tflite"),
            whenIdle(&MainWindow::chooseModel));
    startButton_ = addTool(Icon::Start, "Testar", "Testa o modelo na placa (F5)");
    onEvent(*startButton_, [this] { isTesting() ? stopTest() : startTest(); });
    left += MARGIN;
    onEvent(*addTool(Icon::Report, "Relatório", "Salva o resultado em um arquivo de texto"),
            whenIdle(&MainWindow::saveReport));

    auto* empty = new Fl_Box(left, top, WIDTH - left - 1, TOOLBAR_HEIGHT - 2);
    toolbar->resizable(empty);
    toolbar->end();
}

void MainWindow::buildPages(const PageArea& area) {
    auto* tabs = new Fl_Tabs(area.x, area.y, area.width, area.height);
    tabs->labelsize(TEXT_SIZE);
    const PageArea page{area.x, area.y + LINE_HEIGHT + 2, area.width,
                        area.height - LINE_HEIGHT - 2};
    testPage_ = new TestPage(page);
    boardPage_ = new BoardPage(page);
    layersPage_ = new LayersPage(page);
    memoryPage_ = new MemoryPage(page);
    speedPage_ = new SpeedPage(page);
    new AboutPage(page);
    tabs->end();
    tabs->resizable(testPage_);
    resizable(tabs);

    onEvent(testPage_->browseButton(), [this] {
        if (!isTesting()) chooseModel();
    });
}

void MainWindow::buildStatusBar(int top) {
    auto* bar = new Fl_Group(0, top, WIDTH, STATUS_HEIGHT);
    status_ = new Fl_Box(4, top + 2, WIDTH - PROGRESS_WIDTH - 12, STATUS_HEIGHT - 5, "Pronta");
    status_->box(FL_THIN_DOWN_BOX);
    status_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    status_->labelsize(TEXT_SIZE);
    progress_ =
        new Fl_Progress(WIDTH - PROGRESS_WIDTH - 4, top + 2, PROGRESS_WIDTH, STATUS_HEIGHT - 5);
    progress_->box(FL_THIN_DOWN_BOX);
    progress_->selection_color(colors::NAVY);
    progress_->minimum(0);
    progress_->maximum(100);
    bar->resizable(status_);
    bar->end();
}

int MainWindow::handle(int event) {
    switch (event) {
        case FL_DND_ENTER:
        case FL_DND_DRAG:
        case FL_DND_LEAVE:
        case FL_DND_RELEASE: return 1;
        case FL_PASTE:
            if (!isTesting()) openFile(pathFromUtf8(droppedPath(Fl::event_text())));
            return 1;
        default: return Fl_Double_Window::handle(event);
    }
}

void MainWindow::openFile(const std::filesystem::path& path) {
    const std::string extension = path.extension().string();
    if (extension == ".yaml" || extension == ".yml") return importBoardFile(path);
    if (extension == ".pt" || extension == ".pth") {
        fl_alert(
            "O BoardCheck lê .onnx e .tflite.\n\nPara converter um modelo YOLO:\n"
            "yolo export model=%s format=onnx",
            pathToUtf8(path.filename()).c_str());
        return;
    }
    modelPath_ = path;
    testPage_->showModel(pathToUtf8(path));
    showReport(std::nullopt);
}

void MainWindow::reloadBoards(const std::string& selectedName) {
    BoardLibrary library = loadBoards(boardsFolder());
    if (!library.problems.empty()) {
        std::string message = "Ignorei estas configs:\n";
        for (const std::string& problem : library.problems) message += "\n" + problem;
        fl_alert("%s", message.c_str());
    }
    boardList_->setBoards(std::move(library.boards));
    boardList_->select(selectedName);
    showSelectedBoard();
}

void MainWindow::showSelectedBoard() {
    const Board* board = boardList_->selected();
    if (!board) return;
    testPage_->showBoard(*board);
    boardPage_->showBoard(*board);
    showReport(std::nullopt);
}

void MainWindow::showReport(std::optional<Report> report) {
    report_ = std::move(report);
    const Board* board = boardList_->selected();
    if (!board) return;
    const Report* shown = report_ ? &*report_ : nullptr;
    testPage_->showReport(shown);
    layersPage_->showReport(shown, *board);
    memoryPage_->showReport(shown);
    speedPage_->showReport(shown, *board, testPage_->acceptedSeconds());
}

void MainWindow::createBoard() {
    const std::optional<Board> board = askForNewBoard();
    if (!board) return;
    try {
        saveBoard(*board, boardsFolder());
        reloadBoards(board->name);
    } catch (const BoardConfigError& error) {
        fl_alert("Não criei a placa.\n%s", error.what());
    }
}

void MainWindow::chooseBoardFile() {
    const auto path = askForFile(Fl_Native_File_Chooser::BROWSE_FILE,
                                 "Importar a config de uma placa", "Config de placa\t*.{yaml,yml}");
    if (path) importBoardFile(*path);
}

void MainWindow::importBoardFile(const std::filesystem::path& path) {
    try {
        const Board board = importBoard(path, boardsFolder());
        reloadBoards(board.name);
        status_->copy_label(("Importei " + board.name).c_str());
    } catch (const BoardConfigError& error) {
        fl_alert("Não importei %s.\n%s", pathToUtf8(path.filename()).c_str(), error.what());
    }
}

void MainWindow::removeSelectedBoard() {
    const Board* board = boardList_->selected();
    if (!board) return;
    const int answer = fl_choice("Remover a config de %s?\nO arquivo dela será apagado.",
                                 "Cancelar", "Remover", nullptr, board->name.c_str());
    if (answer != 1) return;
    removeBoard(*board, boardsFolder());
    reloadBoards();
}

void MainWindow::chooseModel() {
    const Board* board = boardList_->selected();
    const std::string extension = board ? acceptedExtensions(*board).front() : ".onnx";
    const std::string filter =
        "Modelo para esta placa\t*" + extension + "\nTodos os modelos\t*.{onnx,tflite}";
    const auto path =
        askForFile(Fl_Native_File_Chooser::BROWSE_FILE, "Abrir modelo", filter.c_str());
    if (path) openFile(*path);
}

void MainWindow::saveReport() {
    if (!report_) {
        fl_message("Faça um teste antes: ainda não há resultado para salvar.");
        return;
    }
    const auto path = askForFile(Fl_Native_File_Chooser::BROWSE_SAVE_FILE, "Salvar relatório",
                                 "Texto\t*.txt", "relatorio-boardcheck.txt");
    if (!path) return;
    std::ofstream file(*path, std::ios::binary);
    file << writeReport(*report_, *boardList_->selected(), pathToUtf8(modelPath_.filename()));
    file.close();
    if (!file) fl_alert("Não consegui gravar em %s.", pathToUtf8(*path).c_str());
}

void MainWindow::startTest() {
    const Board* board = boardList_->selected();
    if (!board) return;
    if (modelPath_.empty()) return chooseModel();
    const std::vector<std::string> extensions = acceptedExtensions(*board);
    if (std::ranges::find(extensions, modelPath_.extension().string()) == extensions.end()) {
        fl_alert("%s roda modelos %s.\nO arquivo aberto é %s.", board->name.c_str(),
                 extensions.front().c_str(), pathToUtf8(modelPath_.filename()).c_str());
        return;
    }

    const VerificationRequest request{*board,
                                      std::filesystem::absolute(modelPath_),
                                      testPage_->acceptedSeconds(),
                                      testPage_->ramMb(),
                                      testPage_->imageSize(),
                                      board->linux() && testPage_->emulateCpu()};
    showReport(std::nullopt);
    testPage_->showTesting();
    boardList_->setVerdict(board->name, std::nullopt);
    boardList_->deactivate();
    startButton_->copy_label("Parar");
    startButton_->image(gui::icon(Icon::Stop, TOOL_ICON_SIZE));
    Fl::add_timeout(ANIMATION_SECONDS, animateProgress, progress_);

    worker_ = std::jthread([this, request](std::stop_token stop) {
        const VerificationContext context{
            programFolder_, [this](const std::string& step) { reportProgress(step); }, stop};
        try {
            deliver(verify(request, context), "Teste concluído");
        } catch (const VerificationCancelled&) {
            deliver(std::nullopt, "Teste interrompido");
        } catch (const std::exception& error) {
            const std::string message = error.what();
            runOnWindowThread(
                [message] { fl_alert("Não consegui testar.\n\n%s", message.c_str()); });
            deliver(std::nullopt, "O teste não terminou");
        }
    });
}

void MainWindow::stopTest() {
    if (!isTesting()) return;
    status_->copy_label("Parando...");
    worker_.request_stop();
}

void MainWindow::reportProgress(const std::string& step) {
    runOnWindowThread([this, step] { status_->copy_label((step + "...").c_str()); });
}

void MainWindow::deliver(std::optional<Report> report, const std::string& message) {
    runOnWindowThread([this, report = std::move(report), message]() mutable {
        finishTest(std::move(report), message);
    });
}

void MainWindow::finishTest(std::optional<Report> report, const std::string& message) {
    worker_.join();
    worker_ = std::jthread();
    Fl::remove_timeout(animateProgress, progress_);
    progress_->value(0);
    startButton_->copy_label("Testar");
    startButton_->image(gui::icon(Icon::Start, TOOL_ICON_SIZE));
    startButton_->redraw();
    boardList_->activate();
    status_->copy_label(message.c_str());

    if (report) boardList_->setVerdict(boardList_->selected()->name, report->verdict());
    showReport(std::move(report));
}

}
