#pragma once

// Decompresses one BC7/BPTC 4x4 block.
// src must point to 16 bytes, dst must point to 64 bytes of RGBA8888 output.
bool decompressBC7(const void *src, void *dst);
