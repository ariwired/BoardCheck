/// @file
/// The rules that turn measurements into verdicts. Nothing here runs a model.
#pragma once

#include <optional>
#include <string>

#include "core/board.hpp"
#include "core/model.hpp"
#include "core/report.hpp"
#include "core/speed.hpp"

namespace boardcheck {

/// A problem if the model is larger than the free flash.
Check checkFlash(const MemoryUse& flash);

/// A problem if the model does not fit, and a warning if it leaves little RAM for the rest.
Check checkRam(const MemoryUse& ram);

/// Like checkRam, but a model that only fits in the external RAM is a warning, not a problem.
Check checkMicrocontrollerRam(const MemoryUse& ram, const MicrocontrollerSpec& spec);

/// `reasonForNoEstimate` is shown when `time` is empty.
Check checkSpeed(const std::optional<TimeEstimate>& time, double acceptedSeconds,
                 const std::string& reasonForNoEstimate);

/// Compares what the model answered on the PC and on the emulated board, output by output. Accepts
/// differences of up to 1%, which come from how each processor rounds numbers.
Check checkSameAnswers(const ModelAnswers& pc, const ModelAnswers& board);

}
