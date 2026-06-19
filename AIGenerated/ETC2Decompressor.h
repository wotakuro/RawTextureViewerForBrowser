#pragma once

// Decompresses one ETC2 RGB8 4x4 block.
// src must point to 8 bytes, dst must point to 64 bytes of RGBA8888 output.
bool decompressETC2RGB(const void *src, void *dst);

// Decompresses one ETC2 RGB8 punchthrough alpha 4x4 block.
// src must point to 8 bytes, dst must point to 64 bytes of RGBA8888 output.
bool decompressETC2RGBA1(const void *src, void *dst);

// Decompresses one ETC2 RGBA8/EAC 4x4 block.
// src must point to 16 bytes, dst must point to 64 bytes of RGBA8888 output.
bool decompressETC2RGBA8(const void *src, void *dst);
