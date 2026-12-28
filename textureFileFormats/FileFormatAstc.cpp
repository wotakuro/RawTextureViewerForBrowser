#include "FileFormatAstc.h"

bool FileFormatAstc::LoadHeader(const uint8_t* data, int size) {
    if (size < 16 || data[6] != 1 || (Read32(data + 12) >> 8) != 1) return false;
    const uint32_t w = Read32(data + 7) & 0xffffff;
    const uint32_t h = Read32(data + 10) & 0xffffff;
    if (!SetDimensions(w, h, 1)) return false;
    for (int i = 0; SetAstc(i); ++i) {
        if (blockWidth == data[4] && blockHeight == data[5]) return SetLevel(0, 16, size);
    }
    return false;
}
