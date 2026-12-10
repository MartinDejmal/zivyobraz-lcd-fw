#pragma once

#include "display_hal.h"

namespace zivyobraz::display {

// Creates the display backend selected by the board header (ZO_DISPLAY_BACKEND).
// Returns nullptr on allocation failure.
IDisplay* createDisplay();

}  // namespace zivyobraz::display
