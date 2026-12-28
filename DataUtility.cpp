#include "DataUtility.h"
#include "3rdParty/astc_decomp/astc_decomp.h"
#include "AIGenerated/BC7Decompressor.h"
#include "AIGenerated/DXTDecompressor.h"
#include "AIGenerated/ETC2Decompressor.h"

namespace {
using Format = IFileFormat::TextureFormat;
using Decoder = bool (*)(const void*, void*);

bool DecodeBC1RGB(const void* src, void* dst) {
    if (!decompressDXT1(src, dst)) return false;
    auto* pixels = static_cast<uint8_t*>(dst);
    for (int i = 0; i < 16; ++i) pixels[i * 4 + 3] = 255;
    return true;
}

// 端の不完全なブロックは画像の範囲内だけ書き込む。
void CopyBlock(uint8_t* dest, const uint8_t* block, int x, int y, int w, int h,
               int bw, int bh, int rx, int ry, bool flipX, bool flipY) {
    const int columns = std::min(bw, w - x), rows = std::min(bh, h - y);
    const int outWidth = (w + rx - 1) / rx, outHeight = (h + ry - 1) / ry;
    if (rx == 1 && ry == 1 && !flipX) {
        for (int row = 0; row < rows; ++row) {
            const int dy = flipY ? h - 1 - y - row : y + row;
            std::memcpy(dest + (dy * w + x) * 4, block + row * bw * 4, columns * 4);
        }
        return;
    }
    // 縮小時は各区間の中央を取り、最後の区間は画像の端に収める。
    for (int row = 0; row < rows; ++row) {
        const int sy = y + row;
        if (sy % ry != ry / 2 && !(sy == h - 1 && sy % ry < ry / 2)) continue;
        const int dy = flipY ? outHeight - 1 - sy / ry : sy / ry;
        for (int col = 0; col < columns; ++col) {
            const int sx = x + col;
            if (sx % rx != rx / 2 && !(sx == w - 1 && sx % rx < rx / 2)) continue;
            const int dx = flipX ? outWidth - 1 - sx / rx : sx / rx;
            std::memcpy(dest + (dy * outWidth + dx) * 4, block + (row * bw + col) * 4, 4);
        }
    }
}
}

bool DataUtility::Decode(const IFileFormat& file, int mip, int rx, int ry,
                         uint8_t* dest, const uint8_t* src) {
    const int width = file.GetWidth(mip), height = file.GetHeight(mip);
    const int bw = file.BlockWidth(), bh = file.BlockHeight();
    const Format format = file.GetFormat();
    Decoder decoder = nullptr;
    switch (format) {
        case Format::TextureASTC: break;
        case Format::TextureDXT1: decoder = decompressDXT1; break;
        case Format::TextureDXT1RGB: decoder = DecodeBC1RGB; break;
        case Format::TextureDXT3: decoder = decompressDXT3; break;
        case Format::TextureDXT5: decoder = decompressDXT5; break;
        case Format::TextureBC7: decoder = decompressBC7; break;
        case Format::TextureETC2:
            if (file.AlphaBits() == 8) decoder = decompressETC2RGBA8;
            else {
                decoder = file.AlphaBits() == 1 ? decompressETC2RGBA1 : decompressETC2RGB;

            }
            break;
        case Format::TextureRGBA8: case Format::TextureBGRA8: break;
    }
    uint8_t block[12 * 12 * 4];
    for (int y = 0; y < height; y += bh) {
        for (int x = 0; x < width; x += bw) {
            if (decoder) {
                if (!decoder(src, block)) return false;
            } else if (format == Format::TextureASTC) {
                if (!basisu::astc::decompress(block, src, !file.IsLinearColor(), bw, bh)) return false;
            } else {
                std::memcpy(block, src, 4);
                if (format == Format::TextureBGRA8) std::swap(block[0], block[2]);
            }
            CopyBlock(dest, block, x, y, width, height, bw, bh, rx, ry, file.FlipX(), file.FlipY());
            src += file.BlockBytes();
        }
    }
    return true;
}

void DataUtility::YFlipRGBAImage(uint8_t* dest, const uint8_t* src, int width, int height) {
    const int stride = width * 4;
    for (int y = 0; y < height; ++y) {
        std::memcpy(dest + (height - 1 - y) * stride, src + y * stride, stride);
    }
}
