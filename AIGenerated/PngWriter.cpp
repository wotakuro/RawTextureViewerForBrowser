#include "PngWriter.h"

#include <stdint.h>
#include <string.h>

namespace {

static const size_t kPngSignatureSize = 8;
static const size_t kChunkOverhead = 12;
static const size_t kIhdrDataSize = 13;
static const size_t kZlibHeaderSize = 2;
static const size_t kDeflateBlockHeaderSize = 5;
static const size_t kAdler32Size = 4;
static const uint32_t kMaxStoredBlockSize = 65535;

static bool checked_add(size_t a, size_t b, size_t *out)
{
    if (!out || a > ((size_t)-1) - b) {
        return false;
    }
    *out = a + b;
    return true;
}

static bool checked_mul(size_t a, size_t b, size_t *out)
{
    if (!out || (a != 0 && b > ((size_t)-1) / a)) {
        return false;
    }
    *out = a * b;
    return true;
}

static void write_be32(uint8_t *dst, uint32_t v)
{
    dst[0] = (uint8_t)(v >> 24);
    dst[1] = (uint8_t)(v >> 16);
    dst[2] = (uint8_t)(v >> 8);
    dst[3] = (uint8_t)v;
}

static uint32_t crc32_update(uint32_t crc, const uint8_t *data, size_t size)
{
    crc = ~crc;
    for (size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit) {
            const uint32_t mask = 0u - (crc & 1u);
            crc = (crc >> 1) ^ (0xedb88320u & mask);
        }
    }
    return ~crc;
}

static uint32_t adler32_update(uint32_t adler, const uint8_t *data, size_t size)
{
    const uint32_t mod = 65521;
    uint32_t a = adler & 0xffffu;
    uint32_t b = (adler >> 16) & 0xffffu;

    for (size_t i = 0; i < size; ++i) {
        a += data[i];
        if (a >= mod) {
            a -= mod;
        }
        b += a;
        if (b >= mod) {
            b %= mod;
        }
    }

    return (b << 16) | a;
}

struct Writer {
    uint8_t *dst;
    size_t capacity;
    size_t offset;

    bool write(const void *data, size_t size)
    {
        if (offset > capacity || size > capacity - offset) {
            return false;
        }
        memcpy(dst + offset, data, size);
        offset += size;
        return true;
    }

    bool write_u8(uint8_t v)
    {
        return write(&v, 1);
    }

    bool write_be32(uint32_t v)
    {
        uint8_t bytes[4];
        ::write_be32(bytes, v);
        return write(bytes, sizeof(bytes));
    }
};

static bool begin_chunk(Writer *writer, const char type[4], uint32_t dataSize, size_t *crcOffset)
{
    if (!writer->write_be32(dataSize)) {
        return false;
    }
    *crcOffset = writer->offset;
    return writer->write(type, 4);
}

static bool end_chunk(Writer *writer, size_t crcOffset)
{
    const uint32_t crc = crc32_update(0, writer->dst + crcOffset, writer->offset - crcOffset);
    return writer->write_be32(crc);
}

static bool get_dimensions(int width, int height, size_t *rowBytes, size_t *imageBytes)
{
    if (width <= 0 || height <= 0) {
        return false;
    }

    size_t pixelBytes = 0;
    if (!checked_mul((size_t)width, 4, &pixelBytes)) {
        return false;
    }
    if (!checked_add(pixelBytes, 1, rowBytes)) {
        return false;
    }
    return checked_mul(*rowBytes, (size_t)height, imageBytes);
}

static bool get_stored_block_count(size_t imageBytes, size_t *blockCount)
{
    if (imageBytes == 0) {
        *blockCount = 1;
        return true;
    }
    *blockCount = imageBytes / kMaxStoredBlockSize;
    if ((imageBytes % kMaxStoredBlockSize) != 0) {
        return checked_add(*blockCount, 1, blockCount);
    }
    return true;
}

static bool write_filtered_stream(Writer *writer,
                                  const uint8_t *rgba,
                                  int width,
                                  size_t rowBytes,
                                  size_t streamOffset,
                                  size_t writeSize,
                                  uint32_t *adler)
{
    while (writeSize > 0) {
        const size_t y = streamOffset / rowBytes;
        const size_t rowOffset = streamOffset - y * rowBytes;

        if (rowOffset == 0) {
            const uint8_t filterType = 0;
            if (!writer->write_u8(filterType)) {
                return false;
            }
            *adler = adler32_update(*adler, &filterType, 1);
            ++streamOffset;
            --writeSize;
            continue;
        }

        const size_t pixelOffset = rowOffset - 1;
        const size_t rowDataRemaining = (rowBytes - 1) - pixelOffset;
        const size_t copySize = (writeSize < rowDataRemaining) ? writeSize : rowDataRemaining;
        const uint8_t *src = rgba + y * (size_t)width * 4 + pixelOffset;
        if (!writer->write(src, copySize)) {
            return false;
        }
        *adler = adler32_update(*adler, src, copySize);
        streamOffset += copySize;
        writeSize -= copySize;
    }

    return true;
}

} // namespace

size_t GetPngDataSize(int width, int height)
{
    size_t rowBytes = 0;
    size_t imageBytes = 0;
    if (!get_dimensions(width, height, &rowBytes, &imageBytes)) {
        return 0;
    }

    size_t blockCount = 0;
    if (!get_stored_block_count(imageBytes, &blockCount)) {
        return 0;
    }

    size_t idatDataSize = 0;
    if (!checked_add(kZlibHeaderSize, imageBytes, &idatDataSize)) {
        return 0;
    }
    size_t blockHeaderBytes = 0;
    if (!checked_mul(blockCount, kDeflateBlockHeaderSize, &blockHeaderBytes)) {
        return 0;
    }
    if (!checked_add(idatDataSize, blockHeaderBytes, &idatDataSize)) {
        return 0;
    }
    if (!checked_add(idatDataSize, kAdler32Size, &idatDataSize)) {
        return 0;
    }
    if (idatDataSize > 0xffffffffu) {
        return 0;
    }

    size_t result = kPngSignatureSize;
    if (!checked_add(result, kChunkOverhead + kIhdrDataSize, &result)) {
        return 0;
    }
    if (!checked_add(result, kChunkOverhead, &result)) {
        return 0;
    }
    if (!checked_add(result, idatDataSize, &result)) {
        return 0;
    }
    if (!checked_add(result, kChunkOverhead, &result)) {
        return 0;
    }

    return result;
}

size_t CreatePngDataToMemory(void *dst,
                             size_t dstSize,
                             const void *src,
                             int width,
                             int height)
{
    size_t rowBytes = 0;
    size_t imageBytes = 0;
    if (!dst || !src || !get_dimensions(width, height, &rowBytes, &imageBytes)) {
        return 0;
    }

    const size_t requiredPngSize = GetPngDataSize(width, height);
    if (requiredPngSize == 0 || dstSize < requiredPngSize) {
        return 0;
    }

    Writer writer;
    writer.dst = (uint8_t *)dst;
    writer.capacity = dstSize;
    writer.offset = 0;

    static const uint8_t signature[kPngSignatureSize] = {
        0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'
    };
    if (!writer.write(signature, sizeof(signature))) {
        return 0;
    }

    size_t crcOffset = 0;
    if (!begin_chunk(&writer, "IHDR", (uint32_t)kIhdrDataSize, &crcOffset)) {
        return 0;
    }

    uint8_t ihdr[kIhdrDataSize];
    write_be32(ihdr + 0, (uint32_t)width);
    write_be32(ihdr + 4, (uint32_t)height);
    ihdr[8] = 8; // bit depth
    ihdr[9] = 6; // truecolor with alpha
    ihdr[10] = 0; // deflate
    ihdr[11] = 0; // adaptive filtering
    ihdr[12] = 0; // no interlace
    if (!writer.write(ihdr, sizeof(ihdr)) || !end_chunk(&writer, crcOffset)) {
        return 0;
    }

    size_t blockCount = 0;
    if (!get_stored_block_count(imageBytes, &blockCount)) {
        return 0;
    }
    const size_t idatDataSize =
        kZlibHeaderSize +
        blockCount * kDeflateBlockHeaderSize +
        imageBytes +
        kAdler32Size;

    if (!begin_chunk(&writer, "IDAT", (uint32_t)idatDataSize, &crcOffset)) {
        return 0;
    }

    // zlib header: CMF=0x78 (deflate, 32K window), FLG=0x01 (no compression)
    static const uint8_t zlibHeader[kZlibHeaderSize] = { 0x78, 0x01 };
    if (!writer.write(zlibHeader, sizeof(zlibHeader))) {
        return 0;
    }

    uint32_t adler = 1;
    const uint8_t *rgba = (const uint8_t *)src;
    size_t remaining = imageBytes;
    size_t streamOffset = 0;

    while (remaining > 0) {
        const uint16_t blockSize = (remaining > kMaxStoredBlockSize)
            ? (uint16_t)kMaxStoredBlockSize
            : (uint16_t)remaining;
        const bool isFinal = (remaining <= kMaxStoredBlockSize);
        const uint16_t inverseBlockSize = (uint16_t)~blockSize;
        const uint8_t header[kDeflateBlockHeaderSize] = {
            (uint8_t)(isFinal ? 1 : 0),
            (uint8_t)(blockSize & 0xffu),
            (uint8_t)(blockSize >> 8),
            (uint8_t)(inverseBlockSize & 0xffu),
            (uint8_t)(inverseBlockSize >> 8)
        };
        if (!writer.write(header, sizeof(header))) {
            return 0;
        }

        if (!write_filtered_stream(&writer, rgba, width, rowBytes, streamOffset, blockSize, &adler)) {
            return 0;
        }
        streamOffset += blockSize;
        remaining -= blockSize;
    }

    if (!writer.write_be32(adler) || !end_chunk(&writer, crcOffset)) {
        return 0;
    }

    if (!begin_chunk(&writer, "IEND", 0, &crcOffset) || !end_chunk(&writer, crcOffset)) {
        return 0;
    }

    return writer.offset;
}

void CreatePngData(void *dst,
                   size_t dstSize,
                   void *src,
                   int width,
                   int height)
{
    (void)CreatePngDataToMemory(dst, dstSize, src, width, height);
}
