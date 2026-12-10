#pragma once

// TFT_eSPI picks this file up automatically (TFT_eSPI.h: __has_include(<tft_setup.h>)),
// both in our sources and in the library's own translation units. It forwards to the
// board header, so the TFT_eSPI driver and pins are defined in one place only -
// include/boards/<board>.h - and not duplicated as -D flags in platformio.ini.

#include "board.h"

#if ZO_DISPLAY_BACKEND == ZO_BACKEND_TFT_ESPI
#ifndef USER_SETUP_LOADED
#error "TFT_eSPI board header must define USER_SETUP_LOADED and the TFT_eSPI driver/pin macros"
#endif
// The firmware does not use TFT_eSPI touch (no TOUCH_CS): silence the library's
// "TOUCH_CS pin not defined" #warning that otherwise appears in every build.
#ifndef DISABLE_ALL_LIBRARY_WARNINGS
#define DISABLE_ALL_LIBRARY_WARNINGS
#endif
#endif
