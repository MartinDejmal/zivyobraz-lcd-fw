#include "display_factory.h"

#include <new>

#include "board.h"

#if ZO_DISPLAY_BACKEND == ZO_BACKEND_TFT_ESPI
#include "tft_espi_display.h"
#elif ZO_DISPLAY_BACKEND == ZO_BACKEND_SHARP_MIP
#include "sharp_mip_display.h"
#elif ZO_DISPLAY_BACKEND == ZO_BACKEND_ST7701_RGB
#include "st7701/st7701_display.h"
#else
#error "Unknown ZO_DISPLAY_BACKEND - see include/board_defs.h"
#endif

namespace zivyobraz::display {

IDisplay* createDisplay() {
#if ZO_DISPLAY_BACKEND == ZO_BACKEND_TFT_ESPI
  return new (std::nothrow) TftEspiDisplay();
#elif ZO_DISPLAY_BACKEND == ZO_BACKEND_SHARP_MIP
  return new (std::nothrow) SharpMipDisplay();
#elif ZO_DISPLAY_BACKEND == ZO_BACKEND_ST7701_RGB
  return new (std::nothrow) St7701Display();
#endif
}

}  // namespace zivyobraz::display
