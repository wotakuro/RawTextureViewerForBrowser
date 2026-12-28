#include <cstdlib>
#include <cstring>
#include "Base64Encoder.h"
#include "DataUtility.h"
#include "textureFileFormats/TextureFileFormatSelector.h"
#include "AIGenerated/PngWriter.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif

namespace {
constexpr int bufferSize = 64 * 1024 * 1024;
uint8_t* bufferA = nullptr;
uint8_t* bufferB = nullptr;
uint8_t* current = nullptr;
IFileFormat* file = nullptr;
int fileLength = 0, mip = 0, reductionX = 1, reductionY = 1;
enum class Stage { Empty, Header, Body, Pixels, Png, Base64 };
Stage stage = Stage::Empty;
int pngSize = 0;

uint8_t* OtherBuffer() { return current == bufferA ? bufferB : bufferA; }
}

extern "C" {
EMSCRIPTEN_KEEPALIVE int imgExtGetBufferSize() { return bufferSize; }

EMSCRIPTEN_KEEPALIVE void imgExtInitializeBuffer() {
    if (bufferA) return;
    bufferA = static_cast<uint8_t*>(std::malloc(bufferSize * 2));
    if (bufferA) bufferB = bufferA + bufferSize;
}

EMSCRIPTEN_KEEPALIVE void imgExtDestroyBuffer(uint8_t*) {
    std::free(bufferA);
    bufferA = bufferB = current = nullptr;
    file = nullptr;
    stage = Stage::Empty;
}

EMSCRIPTEN_KEEPALIVE uint8_t* imgExtGetWritePtr() {
    stage = Stage::Empty;
    file = nullptr;
    current = bufferA;
    return current;
}

EMSCRIPTEN_KEEPALIVE const uint8_t* imgExtGetCurrentBuffer() { return current; }

EMSCRIPTEN_KEEPALIVE bool imgExtReadImageHeader(int size) {
    if (stage != Stage::Empty || current != bufferA || size <= 0 || size > bufferSize) return false;
    file = TextureFileFormatSelector::CreateFileFormat(current, size);
    if (!file) return false;
    fileLength = size;
    mip = 0;
    reductionX = reductionY = 1;
    stage = Stage::Header;
    return true;
}

EMSCRIPTEN_KEEPALIVE int imgExtGetMipLevelNum() { return file ? file->GetMipLevelNum() : 0; }

EMSCRIPTEN_KEEPALIVE const char* imgExtGetFormatName() {
    if (!file) return "";
    switch (file->GetFormat()) {
        case IFileFormat::TextureASTC: return "ASTC";
        case IFileFormat::TextureDXT1RGB: return "BC1 RGB";
        case IFileFormat::TextureDXT1: return "BC1";
        case IFileFormat::TextureDXT3: return "BC2";
        case IFileFormat::TextureDXT5: return "BC3";
        case IFileFormat::TextureBC7: return "BC7";
        case IFileFormat::TextureETC2:
            if (file->AlphaBits() == 8) return "ETC2 RGBA8";
            return file->AlphaBits() == 1 ? "ETC2 RGB+A1" : "ETC2 RGB";
        case IFileFormat::TextureRGBA8: return "RGBA8";
        case IFileFormat::TextureBGRA8: return "BGRA8";
    }
    return "";
}

EMSCRIPTEN_KEEPALIVE bool imgExtExtractImageBody(int level, int size) {
    if (stage != Stage::Header || size != fileLength ||
        !file->WriteBodyData(level, current, size, bufferB, bufferSize)) return false;
    mip = level;
    current = bufferB;
    stage = Stage::Body;
    return true;
}

EMSCRIPTEN_KEEPALIVE void imgExtSetupBlockDecodeRedeuction(int x, int y) {
    if (stage != Stage::Body) return;
    reductionX = std::clamp(x, 1, file->GetWidth(mip));
    reductionY = std::clamp(y, 1, file->GetHeight(mip));
}

EMSCRIPTEN_KEEPALIVE int imgExtGetDestImgWidth() {
    return file ? (file->GetWidth(mip) + reductionX - 1) / reductionX : 0;
}

EMSCRIPTEN_KEEPALIVE int imgExtGetDestImgHeight() {
    return file ? (file->GetHeight(mip) + reductionY - 1) / reductionY : 0;
}

EMSCRIPTEN_KEEPALIVE void* imgExtDecodeImage() {
    if (stage != Stage::Body ||
        static_cast<uint64_t>(imgExtGetDestImgWidth()) * imgExtGetDestImgHeight() * 4 > bufferSize)
        return nullptr;
    if (!DataUtility::Decode(*file, mip, reductionX, reductionY, bufferA, bufferB)) return nullptr;
    current = bufferA;
    stage = Stage::Pixels;
    return current;
}

EMSCRIPTEN_KEEPALIVE void imgExtYFlipRGBAImage() {
    if (stage != Stage::Pixels) return;
    DataUtility::YFlipRGBAImage(OtherBuffer(), current, imgExtGetDestImgWidth(), imgExtGetDestImgHeight());
    current = OtherBuffer();
}

EMSCRIPTEN_KEEPALIVE int imgExtCreatePngFromRGBAData() {
    if (stage != Stage::Pixels) return 0;
    pngSize = CreatePngDataToMemory(OtherBuffer(), bufferSize, current,
                                    imgExtGetDestImgWidth(), imgExtGetDestImgHeight());
    if (pngSize) {
        current = OtherBuffer();
        stage = Stage::Png;
    }
    return pngSize;
}

EMSCRIPTEN_KEEPALIVE int imgExtBase64Size(int size) {
    return size > 0 && size <= bufferSize ? Base64Encoder::GetBase64EncodeDestSize(size) + 22 : 0;
}

EMSCRIPTEN_KEEPALIVE uint8_t* imgExtBase64Execute(int size) {
    if (stage != Stage::Png || size != pngSize || imgExtBase64Size(size) >= bufferSize) return nullptr;
    uint8_t* output = OtherBuffer();
    std::memcpy(output, "data:image/png;base64,", 22);
    Base64Encoder::Base64Encode(output + 22, current, size);
    current = output;
    stage = Stage::Base64;
    return output;
}
}
