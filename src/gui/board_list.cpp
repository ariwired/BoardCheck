#include "gui/board_list.hpp"

#include <algorithm>

#include <FL/fl_draw.H>

#include "gui/icons.hpp"
#include "gui/theme.hpp"

namespace boardcheck::gui {

namespace {

constexpr int ITEM_HEIGHT = 46;
constexpr int ICON_SIZE = 32;
constexpr int LIGHT_SIZE = 11;
constexpr int TEXT_LEFT = ICON_SIZE + 14;

std::string shortVerdict(Status verdict) {
    switch (verdict) {
        case Status::Skipped:
        case Status::Ok: return "Pode embarcar";
        case Status::Warning: return "Com ressalvas";
        case Status::Problem: return "Não embarca";
    }
    return "";
}

}

BoardList::BoardList(int x, int y, int width, int height) : Fl_Browser_(x, y, width, height) {
    type(FL_HOLD_BROWSER);
    box(FL_DOWN_BOX);
    color(FL_WHITE);
    has_scrollbar(VERTICAL);
    when(FL_WHEN_CHANGED);
}

void BoardList::setBoards(std::vector<Board> boards) {
    new_list();
    boards_ = std::move(boards);
    if (!boards_.empty()) select(std::size_t{0});
    redraw();
}

const Board* BoardList::selected() const { return static_cast<const Board*>(selection()); }

void BoardList::select(const std::string& boardName) {
    const auto board = std::ranges::find(boards_, boardName, &Board::name);
    if (board != boards_.end()) select(static_cast<std::size_t>(board - boards_.begin()));
}

void BoardList::select(std::size_t position) {
    Fl_Browser_::select(&boards_[position]);
    display(&boards_[position]);
}

void BoardList::setVerdict(const std::string& boardName, std::optional<Status> verdict) {
    if (verdict) {
        verdicts_[boardName] = *verdict;
    } else {
        verdicts_.erase(boardName);
    }
    redraw();
}

void* BoardList::item_first() const {
    return boards_.empty() ? nullptr : const_cast<Board*>(&boards_.front());
}

void* BoardList::item_next(void* item) const {
    const Board* next = static_cast<Board*>(item) + 1;
    return next > &boards_.back() ? nullptr : const_cast<Board*>(next);
}

void* BoardList::item_prev(void* item) const {
    return item == item_first() ? nullptr : static_cast<Board*>(item) - 1;
}

int BoardList::item_height(void*) const { return ITEM_HEIGHT; }

/// Zero is enough: long names are cut, and the list does not need to scroll sideways.
int BoardList::item_width(void*) const { return 0; }

void BoardList::item_draw(void* item, int x, int y, int width, int height) const {
    const Board& board = *static_cast<Board*>(item);
    const bool isSelected = item == selection();
    icon(board.linux() ? Icon::LinuxBoard : Icon::Microcontroller, ICON_SIZE)
        ->draw(x + 6, y + (height - ICON_SIZE) / 2);

    const int left = x + TEXT_LEFT;
    const int textWidth = width - TEXT_LEFT - 4;
    fl_color(isSelected ? FL_WHITE : FL_BLACK);
    fl_font(FL_HELVETICA_BOLD, TEXT_SIZE);
    fl_push_clip(left, y, textWidth, height);
    fl_draw(board.name.c_str(), left, y + 18);

    fl_font(FL_HELVETICA, TEXT_SIZE);
    const auto verdict = verdicts_.find(board.name);
    if (verdict == verdicts_.end()) {
        fl_color(isSelected ? FL_WHITE : colors::MUTED);
        fl_draw("Não testada", left, y + 35);
    } else {
        drawLight(left, y + 25, LIGHT_SIZE, statusColor(verdict->second));
        fl_color(isSelected ? FL_WHITE : FL_BLACK);
        fl_draw(shortVerdict(verdict->second).c_str(), left + LIGHT_SIZE + 5, y + 35);
    }
    fl_pop_clip();
}

}
