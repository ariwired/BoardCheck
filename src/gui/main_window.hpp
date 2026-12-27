/// @file
/// Main window: joins the list of boards, the tabs and the test in the background.
#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <thread>

#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Progress.H>

#include "core/report.hpp"
#include "core/verification.hpp"
#include "gui/board_list.hpp"
#include "gui/pages.hpp"

namespace boardcheck::gui {

/// Keeps the open model, the last report and the running test, and tells the tabs what to show. The
/// test's thread is the last member so that it is destroyed first: it waits for the test to stop.
class MainWindow : public Fl_Double_Window {
public:
    /// `programFolder` is where the helper programs and the boards folder are.
    explicit MainWindow(std::filesystem::path programFolder);

    /// Accepts an .onnx or .tflite model or a board config (.yaml).
    void openFile(const std::filesystem::path& path);

    int handle(int event) override;

private:
    /// The items' actions live as long as the window, which only closes with the program.
    void buildMenu(int top);
    void buildToolbar(int top);
    void buildPages(const PageArea& area);
    void buildStatusBar(int top);

    /// Rereads the folder of boards and selects one of them by name.
    void reloadBoards(const std::string& selectedName = "");
    void showSelectedBoard();
    /// Shows the report in every tab. Without a report, the tabs become empty.
    void showReport(std::optional<Report> report);

    void createBoard();
    void chooseBoardFile();
    void importBoardFile(const std::filesystem::path& path);
    void removeSelectedBoard();
    void chooseModel();
    void saveReport();

    /// Tests on another thread, so that the window keeps responding.
    void startTest();
    void stopTest();
    bool isTesting() const { return worker_.joinable(); }
    std::filesystem::path boardsFolder() const { return programFolder_ / "boards"; }

    /// Called by the test's thread; they hand the result over to the window's thread.
    void reportProgress(const std::string& step);
    void deliver(std::optional<Report> report, const std::string& message);
    void finishTest(std::optional<Report> report, const std::string& message);

    std::filesystem::path programFolder_;
    std::filesystem::path modelPath_;
    std::optional<Report> report_;

    BoardList* boardList_ = nullptr;
    TestPage* testPage_ = nullptr;
    BoardPage* boardPage_ = nullptr;
    LayersPage* layersPage_ = nullptr;
    MemoryPage* memoryPage_ = nullptr;
    SpeedPage* speedPage_ = nullptr;
    Fl_Button* startButton_ = nullptr;
    Fl_Box* status_ = nullptr;
    Fl_Progress* progress_ = nullptr;

    std::jthread worker_;
};

}
