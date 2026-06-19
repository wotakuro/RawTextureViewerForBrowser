#include "ETC2Decompressor.h"

#include <stdint.h>
#include <string.h>

/*
 * Portions of this ETC2 decoder are adapted from Mesa's texcompress_etc.c
 * and texcompress_etc_tmp.h.
 *
 * Copyright (C) 2011 LunarG, Inc.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

namespace {

struct ETC2Block {
    int distance;
    uint32_t colorIndices;
    uint64_t alphaIndices;
    const int *modifierTables[2];
    bool flipped;
    bool opaque;
    bool individualMode;
    bool differentialMode;
    bool tMode;
    bool hMode;
    bool planarMode;
    uint8_t baseColors[3][3];
    uint8_t paintColors[4][3];
    uint8_t baseCodeword;
    uint8_t multiplier;
    uint8_t tableIndex;
};

static const int kETC1ModifierTables[8][4] = {
    {   2,   8,   -2,   -8 },
    {   5,  17,   -5,  -17 },
    {   9,  29,   -9,  -29 },
    {  13,  42,  -13,  -42 },
    {  18,  60,  -18,  -60 },
    {  24,  80,  -24,  -80 },
    {  33, 106,  -33, -106 },
    {  47, 183,  -47, -183 }
};

static const int kETC2DistanceTable[8] = {
    3, 6, 11, 16, 23, 32, 41, 64
};

static const int kETC2ModifierTables[16][8] = {
    {  -3,  -6,  -9, -15,  2,  5,  8, 14 },
    {  -3,  -7, -10, -13,  2,  6,  9, 12 },
    {  -2,  -5,  -8, -13,  1,  4,  7, 12 },
    {  -2,  -4,  -6, -13,  1,  3,  5, 12 },
    {  -3,  -6,  -8, -12,  2,  5,  7, 11 },
    {  -3,  -7,  -9, -11,  2,  6,  8, 10 },
    {  -4,  -7,  -8, -11,  3,  6,  7, 10 },
    {  -3,  -5,  -8, -11,  2,  4,  7, 10 },
    {  -2,  -6,  -8, -10,  1,  5,  7,  9 },
    {  -2,  -5,  -8, -10,  1,  4,  7,  9 },
    {  -2,  -4,  -8, -10,  1,  3,  7,  9 },
    {  -2,  -5,  -7, -10,  1,  4,  6,  9 },
    {  -3,  -4,  -7, -10,  2,  3,  6,  9 },
    {  -1,  -2,  -3, -10,  0,  1,  2,  9 },
    {  -4,  -6,  -8,  -9,  3,  5,  7,  8 },
    {  -3,  -5,  -7,  -9,  2,  4,  6,  8 }
};

static const int kETC2ModifierTablesNonOpaque[8][4] = {
    { 0,   8, 0,   -8 },
    { 0,  17, 0,  -17 },
    { 0,  29, 0,  -29 },
    { 0,  42, 0,  -42 },
    { 0,  60, 0,  -60 },
    { 0,  80, 0,  -80 },
    { 0, 106, 0, -106 },
    { 0, 183, 0, -183 }
};

static uint8_t clamp_u8(int value)
{
    if (value < 0) {
        return 0;
    }
    if (value > 255) {
        return 255;
    }
    return (uint8_t)value;
}

static uint8_t expand_4_to_8(uint8_t value)
{
    return (uint8_t)((value << 4) | value);
}

static uint8_t etc1_base_color_diff_hi(uint8_t value)
{
    return (uint8_t)((value & 0xf8) | (value >> 5));
}

static uint8_t etc1_base_color_diff_lo(uint8_t value)
{
    static const int lookup[8] = { 0, 1, 2, 3, -4, -3, -2, -1 };
    const int base = (value >> 3) + lookup[value & 0x7];
    return (uint8_t)((base << 3) | (base >> 2));
}

static uint8_t etc1_base_color_ind_hi(uint8_t value)
{
    return (uint8_t)((value & 0xf0) | ((value & 0xf0) >> 4));
}

static uint8_t etc1_base_color_ind_lo(uint8_t value)
{
    return (uint8_t)(((value & 0x0f) << 4) | (value & 0x0f));
}

static uint8_t base_color1_t_mode(const uint8_t *src, int index)
{
    uint8_t value = 0;
    switch (index) {
    case 0:
        value = (uint8_t)((((src[0] >> 3) & 0x3) << 2) | (src[0] & 0x3));
        break;
    case 1:
        value = (uint8_t)((src[1] >> 4) & 0x0f);
        break;
    case 2:
        value = (uint8_t)(src[1] & 0x0f);
        break;
    }
    return expand_4_to_8(value);
}

static uint8_t base_color2_t_mode(const uint8_t *src, int index)
{
    uint8_t value = 0;
    switch (index) {
    case 0:
        value = (uint8_t)((src[2] >> 4) & 0x0f);
        break;
    case 1:
        value = (uint8_t)(src[2] & 0x0f);
        break;
    case 2:
        value = (uint8_t)((src[3] >> 4) & 0x0f);
        break;
    }
    return expand_4_to_8(value);
}

static uint8_t base_color1_h_mode(const uint8_t *src, int index)
{
    uint8_t value = 0;
    switch (index) {
    case 0:
        value = (uint8_t)((src[0] >> 3) & 0x0f);
        break;
    case 1:
        value = (uint8_t)(((src[0] & 0x7) << 1) | ((src[1] >> 4) & 0x1));
        break;
    case 2:
        value = (uint8_t)((src[1] & 0x8) |
                          (((src[1] & 0x3) << 1) | ((src[2] >> 7) & 0x1)));
        break;
    }
    return expand_4_to_8(value);
}

static uint8_t base_color2_h_mode(const uint8_t *src, int index)
{
    uint8_t value = 0;
    switch (index) {
    case 0:
        value = (uint8_t)((src[2] >> 3) & 0x0f);
        break;
    case 1:
        value = (uint8_t)(((src[2] & 0x7) << 1) | ((src[3] >> 7) & 0x1));
        break;
    case 2:
        value = (uint8_t)((src[3] >> 3) & 0x0f);
        break;
    }
    return expand_4_to_8(value);
}

static uint8_t base_color_o_planar(const uint8_t *src, int index)
{
    int value = 0;
    switch (index) {
    case 0:
        value = (src[0] >> 1) & 0x3f;
        return (uint8_t)((value << 2) | (value >> 4));
    case 1:
        value = ((src[0] & 0x1) << 6) | ((src[1] >> 1) & 0x3f);
        return (uint8_t)((value << 1) | (value >> 6));
    case 2:
        value = ((src[1] & 0x1) << 5) |
                (src[2] & 0x18) |
                (((src[2] & 0x3) << 1) | ((src[3] >> 7) & 0x1));
        return (uint8_t)((value << 2) | (value >> 4));
    }
    return 0;
}

static uint8_t base_color_h_planar(const uint8_t *src, int index)
{
    int value = 0;
    switch (index) {
    case 0:
        value = ((src[3] & 0x7c) >> 1) | (src[3] & 0x1);
        return (uint8_t)((value << 2) | (value >> 4));
    case 1:
        value = (src[4] >> 1) & 0x7f;
        return (uint8_t)((value << 1) | (value >> 6));
    case 2:
        value = ((src[4] & 0x1) << 5) | ((src[5] >> 3) & 0x1f);
        return (uint8_t)((value << 2) | (value >> 4));
    }
    return 0;
}

static uint8_t base_color_v_planar(const uint8_t *src, int index)
{
    int value = 0;
    switch (index) {
    case 0:
        value = ((src[5] & 0x7) << 3) | ((src[6] >> 5) & 0x7);
        return (uint8_t)((value << 2) | (value >> 4));
    case 1:
        value = ((src[6] & 0x1f) << 2) | ((src[7] >> 6) & 0x3);
        return (uint8_t)((value << 1) | (value >> 6));
    case 2:
        value = src[7] & 0x3f;
        return (uint8_t)((value << 2) | (value >> 4));
    }
    return 0;
}

static int get_alpha_index(const ETC2Block *block, int x, int y)
{
    const int bit = ((3 - y) + (3 - x) * 4) * 3;
    return (int)((block->alphaIndices >> bit) & 0x7);
}

static void parse_rgb_block(ETC2Block *block, const uint8_t *src, bool punchthroughAlpha)
{
    static const int lookup[8] = { 0, 1, 2, 3, -4, -3, -2, -1 };
    const int rPlusDr = (src[0] >> 3) + lookup[src[0] & 0x7];
    const int gPlusDg = (src[1] >> 3) + lookup[src[1] & 0x7];
    const int bPlusDb = (src[2] >> 3) + lookup[src[2] & 0x7];
    const bool diffbit = punchthroughAlpha ? false : ((src[3] & 0x2) != 0);

    block->individualMode = false;
    block->differentialMode = false;
    block->tMode = false;
    block->hMode = false;
    block->planarMode = false;
    block->opaque = punchthroughAlpha ? ((src[3] & 0x2) != 0) : true;

    if (!diffbit && !punchthroughAlpha) {
        block->individualMode = true;
        for (int i = 0; i < 3; ++i) {
            block->baseColors[0][i] = etc1_base_color_ind_hi(src[i]);
            block->baseColors[1][i] = etc1_base_color_ind_lo(src[i]);
        }
    } else if (rPlusDr < 0 || rPlusDr > 31) {
        block->tMode = true;
        for (int i = 0; i < 3; ++i) {
            block->baseColors[0][i] = base_color1_t_mode(src, i);
            block->baseColors[1][i] = base_color2_t_mode(src, i);
        }

        block->distance = kETC2DistanceTable[(((src[3] >> 2) & 0x3) << 1) |
                                             (src[3] & 0x1)];
        for (int i = 0; i < 3; ++i) {
            block->paintColors[0][i] = block->baseColors[0][i];
            block->paintColors[1][i] = clamp_u8(block->baseColors[1][i] + block->distance);
            block->paintColors[2][i] = block->baseColors[1][i];
            block->paintColors[3][i] = clamp_u8(block->baseColors[1][i] - block->distance);
        }
    } else if (gPlusDg < 0 || gPlusDg > 31) {
        block->hMode = true;
        for (int i = 0; i < 3; ++i) {
            block->baseColors[0][i] = base_color1_h_mode(src, i);
            block->baseColors[1][i] = base_color2_h_mode(src, i);
        }

        const int baseValue0 = (block->baseColors[0][0] << 16) +
                               (block->baseColors[0][1] << 8) +
                               block->baseColors[0][2];
        const int baseValue1 = (block->baseColors[1][0] << 16) +
                               (block->baseColors[1][1] << 8) +
                               block->baseColors[1][2];
        block->distance = kETC2DistanceTable[(src[3] & 0x4) |
                                             ((src[3] & 0x1) << 1) |
                                             (baseValue0 >= baseValue1)];
        for (int i = 0; i < 3; ++i) {
            block->paintColors[0][i] = clamp_u8(block->baseColors[0][i] + block->distance);
            block->paintColors[1][i] = clamp_u8(block->baseColors[0][i] - block->distance);
            block->paintColors[2][i] = clamp_u8(block->baseColors[1][i] + block->distance);
            block->paintColors[3][i] = clamp_u8(block->baseColors[1][i] - block->distance);
        }
    } else if (bPlusDb < 0 || bPlusDb > 31) {
        block->planarMode = true;
        block->opaque = true;
        for (int i = 0; i < 3; ++i) {
            block->baseColors[0][i] = base_color_o_planar(src, i);
            block->baseColors[1][i] = base_color_h_planar(src, i);
            block->baseColors[2][i] = base_color_v_planar(src, i);
        }
    } else {
        block->differentialMode = true;
        for (int i = 0; i < 3; ++i) {
            block->baseColors[0][i] = etc1_base_color_diff_hi(src[i]);
            block->baseColors[1][i] = etc1_base_color_diff_lo(src[i]);
        }
    }

    if (block->individualMode || block->differentialMode) {
        const int table1 = (src[3] >> 5) & 0x7;
        const int table2 = (src[3] >> 2) & 0x7;
        block->modifierTables[0] = (!punchthroughAlpha || block->opaque)
            ? kETC1ModifierTables[table1]
            : kETC2ModifierTablesNonOpaque[table1];
        block->modifierTables[1] = (!punchthroughAlpha || block->opaque)
            ? kETC1ModifierTables[table2]
            : kETC2ModifierTablesNonOpaque[table2];
        block->flipped = (src[3] & 0x1) != 0;
    }

    block->colorIndices = ((uint32_t)src[4] << 24) |
                          ((uint32_t)src[5] << 16) |
                          ((uint32_t)src[6] << 8) |
                          (uint32_t)src[7];
}

static void fetch_rgb_texel(const ETC2Block *block,
                            int x,
                            int y,
                            uint8_t *dst,
                            bool punchthroughAlpha)
{
    const int bit = y + x * 4;
    const int idx = (int)(((block->colorIndices >> (15 + bit)) & 0x2) |
                          ((block->colorIndices >> bit) & 0x1));

    dst[3] = 255;

    if (block->individualMode || block->differentialMode) {
        if (punchthroughAlpha && !block->opaque && idx == 2) {
            dst[0] = dst[1] = dst[2] = dst[3] = 0;
            return;
        }

        const int subblock = block->flipped ? (y >= 2) : (x >= 2);
        const uint8_t *baseColor = block->baseColors[subblock];
        const int modifier = block->modifierTables[subblock][idx];
        dst[0] = clamp_u8(baseColor[0] + modifier);
        dst[1] = clamp_u8(baseColor[1] + modifier);
        dst[2] = clamp_u8(baseColor[2] + modifier);
    } else if (block->tMode || block->hMode) {
        if (punchthroughAlpha && !block->opaque && idx == 2) {
            dst[0] = dst[1] = dst[2] = dst[3] = 0;
            return;
        }

        dst[0] = block->paintColors[idx][0];
        dst[1] = block->paintColors[idx][1];
        dst[2] = block->paintColors[idx][2];
    } else if (block->planarMode) {
        const int red = (x * (block->baseColors[1][0] - block->baseColors[0][0]) +
                         y * (block->baseColors[2][0] - block->baseColors[0][0]) +
                         4 * block->baseColors[0][0] + 2) >> 2;
        const int green = (x * (block->baseColors[1][1] - block->baseColors[0][1]) +
                           y * (block->baseColors[2][1] - block->baseColors[0][1]) +
                           4 * block->baseColors[0][1] + 2) >> 2;
        const int blue = (x * (block->baseColors[1][2] - block->baseColors[0][2]) +
                          y * (block->baseColors[2][2] - block->baseColors[0][2]) +
                          4 * block->baseColors[0][2] + 2) >> 2;
        dst[0] = clamp_u8(red);
        dst[1] = clamp_u8(green);
        dst[2] = clamp_u8(blue);
    }
}

static void parse_alpha8_block(ETC2Block *block, const uint8_t *src)
{
    block->baseCodeword = src[0];
    block->multiplier = (uint8_t)((src[1] >> 4) & 0x0f);
    block->tableIndex = (uint8_t)(src[1] & 0x0f);
    block->alphaIndices = ((uint64_t)src[2] << 40) |
                          ((uint64_t)src[3] << 32) |
                          ((uint64_t)src[4] << 24) |
                          ((uint64_t)src[5] << 16) |
                          ((uint64_t)src[6] << 8) |
                          (uint64_t)src[7];
}

static void fetch_alpha8_texel(const ETC2Block *block, int x, int y, uint8_t *dst)
{
    const int idx = get_alpha_index(block, x, y);
    const int modifier = kETC2ModifierTables[block->tableIndex][idx];
    dst[3] = clamp_u8(block->baseCodeword + modifier * block->multiplier);
}

static void decompress_rgb_common(const uint8_t *src, uint8_t *dst, bool punchthroughAlpha)
{
    ETC2Block block;
    memset(&block, 0, sizeof(block));
    parse_rgb_block(&block, src, punchthroughAlpha);

    for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 4; ++x) {
            fetch_rgb_texel(&block, x, y, dst + (y * 4 + x) * 4, punchthroughAlpha);
        }
    }
}

} // namespace

bool decompressETC2RGB(const void *src, void *dst)
{
    if (!src || !dst) {
        return false;
    }

    decompress_rgb_common((const uint8_t *)src, (uint8_t *)dst, false);
    return true;
}

bool decompressETC2RGBA1(const void *src, void *dst)
{
    if (!src || !dst) {
        return false;
    }

    decompress_rgb_common((const uint8_t *)src, (uint8_t *)dst, true);
    return true;
}

bool decompressETC2RGBA8(const void *src, void *dst)
{
    if (!src || !dst) {
        return false;
    }

    const uint8_t *blockBytes = (const uint8_t *)src;
    uint8_t *rgba = (uint8_t *)dst;
    ETC2Block block;
    memset(&block, 0, sizeof(block));

    parse_rgb_block(&block, blockBytes + 8, false);
    parse_alpha8_block(&block, blockBytes);

    for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 4; ++x) {
            uint8_t *pixel = rgba + (y * 4 + x) * 4;
            fetch_rgb_texel(&block, x, y, pixel, false);
            fetch_alpha8_texel(&block, x, y, pixel);
        }
    }

    return true;
}
