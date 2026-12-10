#include "log.h"

#include "board.h"

// Boards whose Serial is the native USB (ARDUINO_USB_CDC_ON_BOOT) can mirror the
// log to UART0 (GPIO43/44) as well - board header: #define ZO_LOG_MIRROR_UART0 1.
#if defined(ZO_LOG_MIRROR_UART0) && ZO_LOG_MIRROR_UART0 && defined(ARDUINO_USB_CDC_ON_BOOT) && ARDUINO_USB_CDC_ON_BOOT
#define ZO_LOG_TO_UART0 1
#else
#define ZO_LOG_TO_UART0 0
#endif

#include <stdarg.h>

namespace zivyobraz::diagnostics {

void logLine(char level, const char* fmt, ...) {
  char buf[256];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);

  // Keep serial output identical to the original behaviour.
  Serial.printf("[%c] %s\n", level, buf);
#if ZO_LOG_TO_UART0
  Serial0.printf("[%c] %s\n", level, buf);
#endif

  // Also push to ring buffer so the web debug tab can display it.
  char fullBuf[260];
  snprintf(fullBuf, sizeof(fullBuf), "[%c] %s", level, buf);
  gLogBuffer.push(String(fullBuf));
}

}  // namespace zivyobraz::diagnostics
