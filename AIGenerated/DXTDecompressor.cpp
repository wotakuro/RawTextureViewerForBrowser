#include "DXTDecompressor.h"

#include <stdint.h>
#include <string.h>

namespace {

static uint16_t read_le16(const uint8_t *src)
{
    return (uint16_t)(src[0] | ((uint16_t)src[1] << 8));
}

static uint32_t read_le32(const uint8_t *src)
{
    return (uint32_t)src[0] |
           ((uint32_t)src[1] << 8) |
           ((uint32_t)src[2] << 16) |
           ((uint32_t)src[3] << 24);
}

static void decode_rgb565(uint16_t color, uint8_t rgba[4])
{
    const uint8_t r = (uint8_t)((color >> 11) & 0x1f);
    const uint8_t g = (uint8_t)((color >> 5) & 0x3f);
    const uint8_t b = (uint8_t)(color & 0x1f);

    rgba[0] = (uint8_t)((r << 3) | (r >> 2));
    rgba[1] = (uint8_t)((g << 2) | (g >> 4));
    rgba[2] = (uint8_t)((b << 3) | (b >> 2));
    rgba[3] = 255;
}

static void build_dxt1_color_table(uint16_t color0,
                                   uint16_t color1,
                                   bool allowTransparent,
                                   uint8_t table[4][4])
{
    decode_rgb565(color0, table[0]);
    decode_rgb565(color1, table[1]);

    if (color0 > color1 || !allowTransparent) {
        table[2][0] = (uint8_t)((2 * table[0][0] + table[1][0]) / 3);
        table[2][1] = (uint8_t)((2 * table[0][1] + table[1][1]) / 3);
        table[2][2] = (uint8_t)((2 * table[0][2] + table[1][2]) / 3);
        table[2][3] = 255;

        table[3][0] = (uint8_t)((table[0][0] + 2 * table[1][0]) / 3);
        table[3][1] = (uint8_t)((table[0][1] + 2 * table[1][1]) / 3);
        table[3][2] = (uint8_t)((table[0][2] + 2 * table[1][2]) / 3);
        table[3][3] = 255;
    } else {
        table[2][0] = (uint8_t)((table[0][0] + table[1][0]) / 2);
        table[2][1] = (uint8_t)((table[0][1] + table[1][1]) / 2);
        table[2][2] = (uint8_t)((table[0][2] + table[1][2]) / 2);
        table[2][3] = 255;

        table[3][0] = 0;
        table[3][1] = 0;
        table[3][2] = 0;
        table[3][3] = 0;
    }
}

static void decompress_dxt_color(const uint8_t *src,
                                 uint8_t *dst,
                                 bool allowTransparent)
{
    uint8_t table[4][4];
    build_dxt1_color_table(read_le16(src), read_le16(src + 2), allowTransparent, table);

    const uint32_t indices = read_le32(src + 4);
    for (int i = 0; i < 16; ++i) {
        const uint8_t index = (uint8_t)((indices >> (i * 2)) & 0x03u);
        memcpy(dst + i * 4, table[index], 4);
    }
}

static void build_dxt5_alpha_table(uint8_t alpha0, uint8_t alpha1, uint8_t table[8])
{
    table[0] = alpha0;
    table[1] = alpha1;

    if (alpha0 > alpha1) {
        table[2] = (uint8_t)((6 * alpha0 + alpha1) / 7);
        table[3] = (uint8_t)((5 * alpha0 + 2 * alpha1) / 7);
        table[4] = (uint8_t)((4 * alpha0 + 3 * alpha1) / 7);
        table[5] = (uint8_t)((3 * alpha0 + 4 * alpha1) / 7);
        table[6] = (uint8_t)((2 * alpha0 + 5 * alpha1) / 7);
        table[7] = (uint8_t)((alpha0 + 6 * alpha1) / 7);
    } else {
        table[2] = (uint8_t)((4 * alpha0 + alpha1) / 5);
        table[3] = (uint8_t)((3 * alpha0 + 2 * alpha1) / 5);
        table[4] = (uint8_t)((2 * alpha0 + 3 * alpha1) / 5);
        table[5] = (uint8_t)((alpha0 + 4 * alpha1) / 5);
        table[6] = 0;
        table[7] = 255;
    }
}

} // namespace

bool decompressDXT1(const void *src, void *dst)
{
    if (!src || !dst) {
        return false;
    }

    decompress_dxt_color((const uint8_t *)src, (uint8_t *)dst, true);
    return true;
}

bool decompressDXT3(const void *src, void *dst)
{
    if (!src || !dst) return false;
    const uint8_t *block = (const uint8_t *)src;
    uint8_t *rgba = (uint8_t *)dst;
    decompress_dxt_color(block + 8, rgba, false);
    for (int i = 0; i < 16; ++i) {
        const int alpha = (block[i / 2] >> (4 * (i % 2))) & 15;
        rgba[4 * i + 3] = alpha * 17;
    }
    return true;
}

bool decompressDXT5(const void *src, void *dst)
{
    if (!src || !dst) {
        return false;
    }

    const uint8_t *block = (const uint8_t *)src;
    uint8_t *rgba = (uint8_t *)dst;

    decompress_dxt_color(block + 8, rgba, false);

    uint8_t alphaTable[8];
    build_dxt5_alpha_table(block[0], block[1], alphaTable);

    uint64_t alphaBits = 0;
    for (int i = 0; i < 6; ++i) {
        alphaBits |= ((uint64_t)block[2 + i]) << (8 * i);
    }

    for (int i = 0; i < 16; ++i) {
        const uint8_t alphaIndex = (uint8_t)((alphaBits >> (i * 3)) & 0x07u);
        rgba[i * 4 + 3] = alphaTable[alphaIndex];
    }

    return true;
}
