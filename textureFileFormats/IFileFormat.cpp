#include "IFileFormat.h"

bool IFileFormat::SetDimensions(uint32_t w, uint32_t h, uint32_t count) {
    if (!w || !h || w > 0xffffff || h > 0xffffff) return false;
    int maxLevels = 1;
    for (uint32_t n = std::max(w, h); n > 1; n >>= 1) ++maxLevels;
    if (count > maxLevels) return false;
    width = w;
    height = h;
    levels = std::max(1u, count);
    return true;
}

bool IFileFormat::SetAstc(int index) {
    static constexpr int blocks[][2] = {
        {4,4}, {5,4}, {5,5}, {6,5}, {6,6}, {8,5}, {8,6},
        {8,8}, {10,5}, {10,6}, {10,8}, {10,10}, {12,10}, {12,12}
    };
    if (index < 0 || index >= 14) return false;
    blockWidth = blocks[index][0];
    blockHeight = blocks[index][1];
    format = TextureASTC;
    return true;
}

void IFileFormat::SetFormat(TextureFormat type, bool isSRGB) {
    format = type;
    srgb = isSRGB;
    if (type == TextureDXT1 || type == TextureDXT1RGB ||
        (type == TextureETC2 && alphaBits != 8)) {
        blockBytes = 8;
    } else if (type == TextureRGBA8 || type == TextureBGRA8) {
        blockWidth = blockHeight = 1;
        blockBytes = 4;
    }
}

uint64_t IFileFormat::LevelSize(int mip) const {
    const uint64_t columns = (GetWidth(mip) + blockWidth - 1) / blockWidth;
    const uint64_t rows = (GetHeight(mip) + blockHeight - 1) / blockHeight;
    return columns * rows * blockBytes;
}

bool IFileFormat::SetLevel(int mip, uint64_t offset, int size) {
    if (offset > static_cast<uint64_t>(size) || LevelSize(mip) > size - offset) return false;
    offsets[mip] = static_cast<int>(offset);
    return true;
}

int IFileFormat::WriteBodyData(int mip, const void* src, int srcSize, void* dst, int dstMax) const {
    if (mip < 0 || mip >= levels || !src || !dst || dstMax < 0 || srcSize < offsets[mip]) return 0;
    const uint64_t bytes = LevelSize(mip);
    if (bytes > static_cast<uint64_t>(dstMax) || bytes > static_cast<uint64_t>(srcSize - offsets[mip])) return 0;
    std::memcpy(dst, static_cast<const uint8_t*>(src) + offsets[mip], bytes);
    return static_cast<int>(bytes);
}
