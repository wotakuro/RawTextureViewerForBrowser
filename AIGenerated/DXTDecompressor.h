#pragma once

// Decompresses one DXT1/BC1 4x4 block.
// src must point to 8 bytes, dst must point to 64 bytes of RGBA8888 output.
bool decompressDXT1(const void *src, void *dst);

// Decompresses one DXT3/BC2 4x4 block with explicit 4-bit alpha.
bool decompressDXT3(const void *src, void *dst);

// Decompresses one DXT5/BC3 4x4 block.
// src must point to 16 bytes, dst must point to 64 bytes of RGBA8888 output.
bool decompressDXT5(const void *src, void *dst);
