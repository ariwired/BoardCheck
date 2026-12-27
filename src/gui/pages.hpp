/// @file
/// The window's tabs. Each one can show a board and, if there is one, the test result: showReport
/// receives nullptr when there is none, and the tab becomes empty.
#pragma once

#include <string>
#include <vector>

#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Int_Input.H>

#include "core/board.hpp"
#include "core/report.hpp"
#include "gui/theme.hpp"

namespace boardcheck::gui {

class CheckList;
class LayerTable;
class MemoryBars;
class LayerMemoryGraph;
class TimeRuler;
class KernelShares;

/// Where a tab's content goes in the window, in pixels.
struct PageArea {
    int x, y, width, height;
};

/// Choice of model, test conditions and result.
class TestPage : public Fl_Group {
public:
    explicit TestPage(const PageArea& area);

    /// Suggests the smallest RAM: a model that fits there fits in the others. Turns off the
    /// conditions that only exist for Linux boards.
    void showBoard(const Board& board);
    void showModel(const std::string& path);
    void showReport(const Report* report);
    void showTesting();

    int ramMb() const;
    int imageSize() const;
    double acceptedSeconds() const;
    bool emulateCpu() const { return emulate_->value() != 0; }
    Fl_Button& browseButton() { return *browse_; }

private:
    ValueField* model_;
    Fl_Button* browse_;
    Fl_Choice* ram_;
    Fl_Int_Input* imageSize_;
    Fl_Int_Input* acceptedMilliseconds_;
    Fl_Check_Button* emulate_;
    CheckList* checks_;
    std::vector<int> ramOptionsMb_;
};

/// The board's data sheet.
class BoardPage : public Fl_Group {
public:
    explicit BoardPage(const PageArea& area);
    void showBoard(const Board& board);

private:
    ValueField* name_;
    ValueField* kind_;
    ValueField* processor_;
    ValueField* flash_;
    ValueField* ram_;
    ValueField* reserved_;
    ValueField* extras_;
    ValueField* method_;
    ValueField* source_;
    ValueField* references_;
};

/// The model's layers, in a table.
class LayersPage : public Fl_Group {
public:
    explicit LayersPage(const PageArea& area);
    void showReport(const Report* report, const Board& board);

private:
    ValueField* input_;
    ValueField* macs_;
    ValueField* weights_;
    LayerTable* table_;
};

/// How much of each memory the model takes, and the peak layer by layer.
class MemoryPage : public Fl_Group {
public:
    explicit MemoryPage(const PageArea& area);
    void showReport(const Report* report);

private:
    MemoryBars* bars_;
    LayerMemoryGraph* graph_;
    ValueField* heaviest_;
};

/// The predicted time range and where the work is.
class SpeedPage : public Fl_Group {
public:
    explicit SpeedPage(const PageArea& area);
    void showReport(const Report* report, const Board& board, double acceptedSeconds);

private:
    ValueField* expected_;
    ValueField* perSecond_;
    ValueField* fastest_;
    ValueField* slowest_;
    ValueField* energy_;
    ValueField* basis_;
    TimeRuler* ruler_;
    KernelShares* shares_;
};

/// Version, license and the papers behind the method.
class AboutPage : public Fl_Group {
public:
    explicit AboutPage(const PageArea& area);
};

}
