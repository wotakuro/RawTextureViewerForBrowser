#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>

class IFileFormat {
public:
    enum TextureFormat {
        TextureASTC, TextureDXT1, TextureDXT1RGB, TextureDXT3, TextureDXT5,
        TextureBC7, TextureETC2, TextureRGBA8, TextureBGRA8
    };

    virtual bool LoadHeader(const uint8_t* data, int size) = 0;
    TextureFormat GetFormat() const { return format; }
    int BlockWidth() const { return blockWidth; }
    int BlockHeight() const { return blockHeight; }
    int BlockBytes() const { return blockBytes; }
    int AlphaBits() const { return alphaBits; }
    int GetWidth(int mip = 0) const { return std::max(1, width >> mip); }
    int GetHeight(int mip = 0) const { return std::max(1, height >> mip); }
    int GetMipLevelNum() const { return levels; }
    bool IsLinearColor() const { return !srgb; }
    bool FlipX() const { return flipX; }
    bool FlipY() const { return flipY; }
    int WriteBodyData(int mip, const void* src, int srcSize, void* dst, int dstMax) const;

protected:
    // 2D テクスチャの最大ミップ数。各レベルの位置はヘッダー検証時に確定する。
    int width = 0, height = 0, levels = 0;
    int offsets[32] = {};
    TextureFormat format = TextureASTC;
    int blockWidth = 4, blockHeight = 4, blockBytes = 16, alphaBits = 0;
    bool srgb = false, flipX = false, flipY = false;

    static uint32_t Read32(const uint8_t* data, bool swap = false) {
        uint32_t value;
        std::memcpy(&value, data, 4);
        return swap ? __builtin_bswap32(value) : value;
    }
    bool SetDimensions(uint32_t w, uint32_t h, uint32_t count);
    bool SetAstc(int index);
    void SetFormat(TextureFormat type, bool isSRGB = false);
    uint64_t LevelSize(int mip) const;
    bool SetLevel(int mip, uint64_t offset, int size);
};
