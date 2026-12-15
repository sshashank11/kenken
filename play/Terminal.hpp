#pragma once

#include <iosfwd>

namespace kenken::play {

// Interactive text interface for machines without a graphical display.
int runTerminal(std::istream& input, std::ostream& output);

} // namespace kenken::play
