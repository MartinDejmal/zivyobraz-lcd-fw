#pragma once

// Board selection.
//
// Every PlatformIO env sets ZO_BOARD_HEADER to one file from include/boards/,
// e.g.  -D ZO_BOARD_HEADER=\"boards/laskakit_espd35.h\"
// That file is the single place where the board's name, display backend,
// resolution and pins live. See docs/adding-a-board.md.

#include "board_defs.h"

#ifndef ZO_BOARD_HEADER
#error "ZO_BOARD_HEADER is not set - add -D ZO_BOARD_HEADER=\\\"boards/<board>.h\\\" to the env in platformio.ini"
#endif

#include ZO_BOARD_HEADER

// --- Required by every board -------------------------------------------------
#ifndef ZO_BOARD_NAME
#error "Board header must define ZO_BOARD_NAME"
#endif
#ifndef ZO_DISPLAY_BACKEND
#error "Board header must define ZO_DISPLAY_BACKEND (see board_defs.h)"
#endif
#ifndef ZO_DISPLAY_TYPE
#error "Board header must define ZO_DISPLAY_TYPE (display type string reported to the server)"
#endif
#if !defined(ZO_DISPLAY_WIDTH) || !defined(ZO_DISPLAY_HEIGHT)
#error "Board header must define ZO_DISPLAY_WIDTH and ZO_DISPLAY_HEIGHT"
#endif

// --- Optional, with defaults --------------------------------------------------
#ifndef ZO_DISPLAY_ROTATION
#define ZO_DISPLAY_ROTATION 0
#endif
#ifndef ZO_DISPLAY_ROUND
#define ZO_DISPLAY_ROUND 0  // 1 = round panel, status screen stays inside the circle
#endif
#ifndef ZO_PIN_MOSI
#define ZO_PIN_MOSI -1
#endif
#ifndef ZO_PIN_SCLK
#define ZO_PIN_SCLK -1
#endif
#ifndef ZO_PIN_CS
#define ZO_PIN_CS -1
#endif
#ifndef ZO_PIN_DC
#define ZO_PIN_DC -1
#endif
#ifndef ZO_PIN_RST
#define ZO_PIN_RST -1
#endif
#ifndef ZO_PIN_BL
#define ZO_PIN_BL -1
#endif
