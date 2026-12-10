#include "image_decoder.h"

#include <pngle.h>

#include <string.h>
#include <vector>

#include "diagnostics/log.h"

namespace zivyobraz::image {

namespace {
constexpr uint8_t kPngSig0 = 0x89;
constexpr uint8_t kPngSig1 = 0x50;

struct ProbeResult {
  ImageFormat format{ImageFormat::Unknown};
  size_t signatureOffset{0};
  std::vector<uint8_t> replayAfterSignature{};
  size_t scannedBytes{0};
  bool found{false};
};

class VectorReplayStream final : public IByteStream {
 public:
  VectorReplayStream(const std::vector<uint8_t>& data, IByteStream& fallback)
      : data_(data), fallback_(fallback) {}

  int readByte() override {
    if (idx_ < data_.size()) {
      return data_[idx_++];
    }
    return fallback_.readByte();
  }

 private:
  const std::vector<uint8_t>& data_;
  IByteStream& fallback_;
  size_t idx_{0};
};

bool isKnownSignature(uint8_t a, uint8_t b, ImageFormat& fmt) {
  if (a == kPngSig0 && b == kPngSig1) {
    fmt = ImageFormat::Png;
    return true;
  }
  if (a == 'Z' && b == '1') {
    fmt = ImageFormat::Z1;
    return true;
  }
  if (a == 'Z' && b == '2') {
    fmt = ImageFormat::Z2;
    return true;
  }
  if (a == 'Z' && b == '3') {
    fmt = ImageFormat::Z3;
    return true;
  }
  return false;
}

ProbeResult probeSignature(IByteStream& source, size_t probeLimit) {
  ProbeResult result;
  std::vector<uint8_t> scanned;
  scanned.reserve(probeLimit);

  while (scanned.size() < probeLimit) {
    const int v = source.readByte();
    if (v < 0) {
      break;
    }
    scanned.push_back(static_cast<uint8_t>(v));
    if (scanned.size() < 2) {
      continue;
    }

    ImageFormat fmt = ImageFormat::Unknown;
    if (isKnownSignature(scanned[scanned.size() - 2], scanned[scanned.size() - 1], fmt)) {
      result.format = fmt;
      result.signatureOffset = scanned.size() - 2;
      result.found = true;
      if (scanned.size() > result.signatureOffset + 2) {
        result.replayAfterSignature.assign(scanned.begin() + result.signatureOffset + 2,
                                           scanned.end());
      }
      break;
    }
  }

  result.scannedBytes = scanned.size();
  return result;
}

// zivyobraz-fw accepts a Z stream that ends early when at least 95 % of the
// pixels arrived (the server sometimes leaves out the last run); the rest is
// filled white. Same rule here, so a missing last pixel does not drop the image.
bool acceptShortZStream(IndexedFramebuffer& framebuffer, size_t pixelPos, DecodeResult& result) {
  const size_t totalPixels = framebuffer.pixelCount();
  if (pixelPos < totalPixels * 95 / 100) {
    return false;
  }
  ZO_LOGW("Z stream ended early: %u/%u pixels, rest filled white", static_cast<unsigned>(pixelPos),
          static_cast<unsigned>(totalPixels));
  for (size_t p = pixelPos; p < totalPixels; ++p) {
    framebuffer.setPixel(static_cast<uint16_t>(p % framebuffer.width()),
                         static_cast<uint16_t>(p / framebuffer.width()), 0);
  }
  result.status = DecodeStatus::Ok;
  result.success = true;
  return true;
}

DecodeResult decodeRleRuns(IByteStream& source, IndexedFramebuffer& framebuffer, uint8_t colorShift,
                           uint8_t countMask, uint8_t maxColor) {
  DecodeResult result;
  const size_t totalPixels = framebuffer.pixelCount();
  size_t pixelPos = 0;

  while (pixelPos < totalPixels) {
    const int runValue = source.readByte();
    if (runValue < 0) {
      if (acceptShortZStream(framebuffer, pixelPos, result)) {
        return result;
      }
      result.status = DecodeStatus::TruncatedData;
      result.errorMessage = "Unexpected EOF in runs";
      return result;
    }
    result.bytesConsumed++;

    const uint8_t raw = static_cast<uint8_t>(runValue);
    const uint8_t color = raw >> colorShift;
    const uint8_t count = raw & countMask;

    if (count == 0) {
      result.status = DecodeStatus::InvalidData;
      result.errorMessage = "Zero-length run";
      return result;
    }
    if (color > maxColor) {
      result.status = DecodeStatus::UnsupportedColor;
      result.errorMessage = "Color index out of range";
      return result;
    }
    if (pixelPos + count > totalPixels) {
      result.status = DecodeStatus::Overflow;
      result.errorMessage = "Run overflows framebuffer";
      return result;
    }

    for (uint8_t i = 0; i < count; ++i) {
      const uint16_t x = static_cast<uint16_t>(pixelPos % framebuffer.width());
      const uint16_t y = static_cast<uint16_t>(pixelPos / framebuffer.width());
      if (!framebuffer.setPixel(x, y, color)) {
        result.status = DecodeStatus::FramebufferError;
        result.errorMessage = "Failed to write framebuffer pixel";
        return result;
      }
      pixelPos++;
      result.pixelsDecoded++;
    }
  }

  result.status = DecodeStatus::Ok;
  result.success = true;
  return result;
}

// --- PNG (pngle, streaming) -------------------------------------------------

// RGBA -> palette index of the 7-colour scheme (0 white, 1 black, 2 red,
// 3 yellow, 4 green, 5 blue, 6 orange). Same thresholds as zivyobraz-fw TYPE_7C.
uint8_t rgbaToColorIndex(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
  if (a == 0) {
    return 0;  // transparent = white
  }
  if (r > 200 && g > 80 && g < 180 && b < 80) {
    return 6;
  }
  if (r > 128 && r > (g + 80) && r > (b + 80)) {
    return 2;
  }
  if (r > 128 && g > 128 && b < 80) {
    return 3;
  }
  if (g > 128 && g > (r + 80) && g > (b + 80)) {
    return 4;
  }
  if (b > 128 && b > (r + 80) && b > (g + 80)) {
    return 5;
  }
  const uint8_t gray = static_cast<uint8_t>((r * 77 + g * 150 + b * 29) >> 8);
  return (gray <= 160) ? 1 : 0;
}

struct PngContext {
  IndexedFramebuffer* fb{nullptr};
  size_t pixels{0};
  size_t outOfBounds{0};
  uint32_t width{0};
  uint32_t height{0};
  bool done{false};
};

void pngOnInit(pngle_t* png, uint32_t w, uint32_t h) {
  auto* ctx = static_cast<PngContext*>(pngle_get_user_data(png));
  ctx->width = w;
  ctx->height = h;
  if (w != ctx->fb->width() || h != ctx->fb->height()) {
    ZO_LOGW("PNG %lux%lu differs from display %ux%u, extra pixels are clipped",
            static_cast<unsigned long>(w), static_cast<unsigned long>(h), ctx->fb->width(),
            ctx->fb->height());
  }
  ctx->fb->fill(0);
}

void pngOnDraw(pngle_t* png, uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint8_t rgba[4]) {
  auto* ctx = static_cast<PngContext*>(pngle_get_user_data(png));
  const uint8_t color = rgbaToColorIndex(rgba[0], rgba[1], rgba[2], rgba[3]);
  // w/h > 1 only for interlaced (Adam7) previews - fill the whole block.
  for (uint32_t dy = 0; dy < h; ++dy) {
    for (uint32_t dx = 0; dx < w; ++dx) {
      const uint32_t px = x + dx;
      const uint32_t py = y + dy;
      if (px >= ctx->fb->width() || py >= ctx->fb->height()) {
        ctx->outOfBounds++;
        continue;
      }
      ctx->fb->setPixel(static_cast<uint16_t>(px), static_cast<uint16_t>(py), color);
    }
  }
  ctx->pixels++;
  if ((ctx->pixels & 0x3FFF) == 0) {
    yield();
  }
}

void pngOnDone(pngle_t* png) {
  static_cast<PngContext*>(pngle_get_user_data(png))->done = true;
}

DecodeResult decodePng(IByteStream& source, IndexedFramebuffer& framebuffer) {
  DecodeResult result;
  result.format = ImageFormat::Png;

  pngle_t* png = pngle_new();
  if (png == nullptr) {
    result.status = DecodeStatus::FramebufferError;
    result.errorMessage = "PNG decoder alloc failed";
    return result;
  }
  PngContext ctx;
  ctx.fb = &framebuffer;
  pngle_set_user_data(png, &ctx);
  pngle_set_init_callback(png, pngOnInit);
  pngle_set_draw_callback(png, pngOnDraw);
  pngle_set_done_callback(png, pngOnDone);

  // The probe consumed the first two signature bytes (0x89 'P').
  constexpr size_t kBufSize = 1024;
  uint8_t buf[kBufSize];
  buf[0] = kPngSig0;
  buf[1] = kPngSig1;
  size_t have = 2;
  bool eof = false;

  while (!ctx.done) {
    while (!eof && have < kBufSize) {
      const int b = source.readByte();
      if (b < 0) {
        eof = true;
        break;
      }
      buf[have++] = static_cast<uint8_t>(b);
      result.bytesConsumed++;
    }
    if (have == 0) {
      break;  // EOF and nothing buffered
    }
    const int eaten = pngle_feed(png, buf, have);
    if (eaten < 0) {
      result.status = DecodeStatus::InvalidData;
      result.errorMessage = String("PNG: ") + pngle_error(png);
      pngle_destroy(png);
      return result;
    }
    if (eaten == 0 && eof) {
      break;  // decoder wants more data but the stream ended
    }
    if (static_cast<size_t>(eaten) < have) {
      memmove(buf, buf + eaten, have - eaten);
    }
    have -= static_cast<size_t>(eaten);
  }
  pngle_destroy(png);

  result.pixelsDecoded = ctx.pixels;
  if (!ctx.done) {
    result.status = DecodeStatus::TruncatedData;
    result.errorMessage = "PNG stream ended early";
    return result;
  }
  if (ctx.outOfBounds > 0) {
    ZO_LOGW("PNG: %u pixels outside the display were clipped",
            static_cast<unsigned int>(ctx.outOfBounds));
  }
  result.status = DecodeStatus::Ok;
  result.success = true;
  return result;
}

}  // namespace

DecodeResult ImageDecoderFacade::decode(IByteStream& source, IndexedFramebuffer& framebuffer,
                                        size_t probeLimit) const {
  DecodeResult result;

  const ProbeResult probe = probeSignature(source, probeLimit);
  result.format = probe.format;
  result.signatureOffset = probe.signatureOffset;

  if (!probe.found) {
    result.status = DecodeStatus::UnknownFormat;
    result.errorMessage = "No supported signature in probe window";
    ZO_LOGW("Signature probe failed after %u bytes", static_cast<unsigned int>(probe.scannedBytes));
    return result;
  }

  ZO_LOGI("Signature probe: format=%d offset=%u scanned=%u", static_cast<int>(probe.format),
          static_cast<unsigned int>(probe.signatureOffset),
          static_cast<unsigned int>(probe.scannedBytes));

  VectorReplayStream decodeStream(probe.replayAfterSignature, source);

  if (probe.format == ImageFormat::Png) {
    result = decodePng(decodeStream, framebuffer);
    result.signatureOffset = probe.signatureOffset;
    return result;
  }

  switch (probe.format) {
    case ImageFormat::Z1:
      result = decodeZ1(decodeStream, framebuffer);
      break;
    case ImageFormat::Z2:
      result = decodeZ2(decodeStream, framebuffer);
      break;
    case ImageFormat::Z3:
      result = decodeZ3(decodeStream, framebuffer);
      break;
    default:
      result.status = DecodeStatus::UnknownFormat;
      result.errorMessage = "No decoder available";
      break;
  }

  result.format = probe.format;
  result.signatureOffset = probe.signatureOffset;
  return result;
}

DecodeResult ImageDecoderFacade::decodeZ1(IByteStream& source, IndexedFramebuffer& framebuffer) const {
  DecodeResult result;
  const size_t totalPixels = framebuffer.pixelCount();
  size_t pixelPos = 0;

  while (pixelPos < totalPixels) {
    const int colorValue = source.readByte();
    if (colorValue < 0) {
      if (acceptShortZStream(framebuffer, pixelPos, result)) {
        return result;
      }
      result.status = DecodeStatus::TruncatedData;
      result.errorMessage = "Unexpected EOF in Z1 color";
      return result;
    }
    const int countValue = source.readByte();
    if (countValue < 0) {
      result.status = DecodeStatus::TruncatedData;
      result.errorMessage = "Unexpected EOF in Z1 count";
      return result;
    }
    result.bytesConsumed += 2;

    const uint8_t color = static_cast<uint8_t>(colorValue);
    const uint8_t count = static_cast<uint8_t>(countValue);

    if (count == 0) {
      result.status = DecodeStatus::InvalidData;
      result.errorMessage = "Zero-length run";
      return result;
    }
    if (color > 6) {
      result.status = DecodeStatus::UnsupportedColor;
      result.errorMessage = "Color index out of range";
      return result;
    }
    if (pixelPos + count > totalPixels) {
      result.status = DecodeStatus::Overflow;
      result.errorMessage = "Run overflows framebuffer";
      return result;
    }

    for (uint8_t i = 0; i < count; ++i) {
      const uint16_t x = static_cast<uint16_t>(pixelPos % framebuffer.width());
      const uint16_t y = static_cast<uint16_t>(pixelPos / framebuffer.width());
      if (!framebuffer.setPixel(x, y, color)) {
        result.status = DecodeStatus::FramebufferError;
        result.errorMessage = "Failed to write framebuffer pixel";
        return result;
      }
      pixelPos++;
      result.pixelsDecoded++;
    }
  }

  result.status = DecodeStatus::Ok;
  result.success = true;
  return result;
}

DecodeResult ImageDecoderFacade::decodeZ2(IByteStream& source, IndexedFramebuffer& framebuffer) const {
  DecodeResult result = decodeRleRuns(source, framebuffer, 6, 0x3F, 3);
  return result;
}

DecodeResult ImageDecoderFacade::decodeZ3(IByteStream& source, IndexedFramebuffer& framebuffer) const {
  DecodeResult result = decodeRleRuns(source, framebuffer, 5, 0x1F, 6);
  return result;
}

}  // namespace zivyobraz::image
