/// @file
/// The list of boards on the left, in the style of a virtual machine manager.
#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include <FL/Fl_Browser_.H>

#include "core/board.hpp"
#include "core/report.hpp"

namespace boardcheck::gui {

/// Shows each board with its icon and last verdict, and owns the boards.
class BoardList : public Fl_Browser_ {
public:
    BoardList(int x, int y, int width, int height);

    /// Replaces the list and selects its first board.
    void setBoards(std::vector<Board> boards);
    /// The selected board, or nullptr if there is none.
    const Board* selected() const;

    /// Keeps the current selection if no board has this name.
    void select(const std::string& boardName);
    void select(std::size_t position);

    /// The verdict of the last test is shown under the board's name.
    void setVerdict(const std::string& boardName, std::optional<Status> verdict);

protected:
    /// Fl_Browser_ walks the list through pointers; here, each item is a Board.
    void* item_first() const override;
    void* item_next(void* item) const override;
    void* item_prev(void* item) const override;
    int item_height(void* item) const override;
    int item_width(void* item) const override;
    void item_draw(void* item, int x, int y, int width, int height) const override;

private:
    std::vector<Board> boards_;
    std::map<std::string, Status> verdicts_;
};

}
