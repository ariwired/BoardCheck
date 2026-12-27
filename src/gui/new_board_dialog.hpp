/// @file
/// The "Nova placa" (new board) dialog: creates a config without editing a file.
#pragma once

#include <optional>

#include "core/board.hpp"

namespace boardcheck::gui {

/// Waits for the user to fill it in. Returns nullopt if they cancel.
std::optional<Board> askForNewBoard();

}
