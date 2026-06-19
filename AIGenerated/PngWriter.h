#pragma once

#include <stddef.h>

// Returns the maximum PNG byte size produced by this writer for the specified
// image size. The actual size is currently equal to this value because IDAT is
// written as uncompressed deflate blocks.
// The source texture format is RGBA8888, 4 bytes per pixel, row-major.
size_t GetPngDataSize(int width, int height);

// Creates PNG bytes in dst and returns the number of bytes written.
// No dynamic memory allocation is performed. Returns 0 when arguments are
// invalid or dst is too small.
size_t CreatePngDataToMemory(void *dst,
                             size_t dstSize,
                             const void *src,
                             int width,
                             int height);

// Compatibility wrapper for the requested signature. Use GetPngDataSize before
// calling, or CreatePngDataToMemory when the written byte count is needed.
void CreatePngData(void *dst,
                   size_t dstSize,
                   void *src,
                   int width,
                   int height);
