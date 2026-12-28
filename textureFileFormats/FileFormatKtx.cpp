#include "FileFormatKtx.h"

bool FileFormatKtx::LoadHeader(const uint8_t* data, int size) {
    if (size < 12 || std::memcmp(data + 7, "\xbb\r\n\x1a\n", 5) != 0) return false;
    if (std::memcmp(data + 4, " 11", 3) == 0) return LoadKtx1(data, size);
    if (std::memcmp(data + 4, " 20", 3) == 0) return LoadKtx2(data, size);
    return false;
}

bool FileFormatKtx::ReadMetadata(const uint8_t* data, uint32_t length, bool swap) {
    while (length) {
        if (length < 4) return false;
        const uint32_t bytes = Read32(data, swap);
        data += 4;
        length -= 4;
        if (!bytes || bytes > length) return false;
        const uint32_t padded = (bytes + 3) & ~3u;
        if (padded > length) return false;
        // KTX 1 は S=r,T=d、KTX 2 は rd の形式。
        constexpr char key[] = "KTXorientation";
        if (bytes >= sizeof(key) && std::memcmp(data, key, sizeof(key)) == 0) {
            const uint8_t* value = data + sizeof(key);
            const uint32_t count = bytes - sizeof(key);
            if (count >= 7 && value[0] == 'S' && value[1] == '=' && value[4] == 'T' && value[5] == '=') {
                flipX = value[2] == 'l';
                flipY = value[6] == 'u';
            } else if (count >= 2) {
                flipX = value[0] == 'l';
                flipY = value[1] == 'u';
            }
        }
        data += padded;
        length -= padded;
    }
    return true;
}

bool FileFormatKtx::SetGlFormat(uint32_t code) {
    if (code >= 0x93b0 && code <= 0x93bd) return SetAstc(code - 0x93b0);
    if (code >= 0x93d0 && code <= 0x93dd) {
        srgb = true;
        return SetAstc(code - 0x93d0);
    }
    if (code >= 0x9274 && code <= 0x9279) {
        constexpr int alpha[] = {0, 1, 8};
        alphaBits = alpha[(code - 0x9274) / 2];
        SetFormat(TextureETC2, code & 1);
        return true;
    }
    switch (code) {
        case 0x8d64: SetFormat(TextureETC2); break;
        case 0x83f0: case 0x8c4c: SetFormat(TextureDXT1RGB, code == 0x8c4c); break;
        case 0x83f1: case 0x8c4d: SetFormat(TextureDXT1, code == 0x8c4d); break;
        case 0x83f2: case 0x8c4e: SetFormat(TextureDXT3, code == 0x8c4e); break;
        case 0x83f3: case 0x8c4f: SetFormat(TextureDXT5, code == 0x8c4f); break;
        case 0x8e8c: case 0x8e8d: SetFormat(TextureBC7, code == 0x8e8d); break;
        case 0x8058: case 0x8c43: case 0x1908: SetFormat(TextureRGBA8, code == 0x8c43); break;
        default: return false;
    }
    return true;
}

bool FileFormatKtx::LoadKtx1(const uint8_t* data, int size) {
    if (size < 64) return false;
    const uint32_t endian = Read32(data + 12);
    if (endian != 0x04030201 && endian != 0x01020304) return false;
    const bool swap = endian == 0x01020304;
    const auto field = [&](int offset) { return Read32(data + offset, swap); };
    if (field(20) != 1 || field(44) || field(48) || field(52) != 1 ||
        !SetDimensions(field(36), field(40), field(56)) || !SetGlFormat(field(28))) return false;
    if (format == TextureRGBA8) {
        if (field(16) != 0x1401) return false;
        if (field(24) == 0x80e1) format = TextureBGRA8;
        else if (field(24) != 0x1908) return false;
    } else if (field(16) || field(24)) return false;

    const uint32_t metadata = field(60);
    if (metadata > static_cast<uint32_t>(size - 64) || !ReadMetadata(data + 64, metadata, swap)) return false;
    int offset = 64 + metadata;
    for (int mip = 0; mip < levels; ++mip) {
        if (size - offset < 4) return false;
        const uint32_t bytes = field(offset);
        offset += 4;
        // 対応形式のブロックはすべて4バイト境界に揃う。
        if (bytes != LevelSize(mip) || !SetLevel(mip, offset, size)) return false;
        offset += bytes;
    }
    return true;
}

bool FileFormatKtx::SetVkFormat(uint32_t code) {
    if (code >= 157 && code <= 184) {
        srgb = (code - 157) % 2;
        return SetAstc((code - 157) / 2);
    }
    if (code >= 147 && code <= 152) return SetGlFormat(0x9274 + code - 147);
    switch (code) {
        case 37: case 43: SetFormat(TextureRGBA8, code == 43); break;
        case 44: case 50: SetFormat(TextureBGRA8, code == 50); break;
        case 131: case 132: SetFormat(TextureDXT1RGB, code == 132); break;
        case 133: case 134: SetFormat(TextureDXT1, code == 134); break;
        case 135: case 136: SetFormat(TextureDXT3, code == 136); break;
        case 137: case 138: SetFormat(TextureDXT5, code == 138); break;
        case 145: case 146: SetFormat(TextureBC7, code == 146); break;
        default: return false;
    }
    return true;
}

bool FileFormatKtx::LoadKtx2(const uint8_t* data, int size) {
    if (size < 80 || Read32(data + 16) != 1 || Read32(data + 28) || Read32(data + 32) ||
        Read32(data + 36) != 1 || Read32(data + 44) ||
        !SetDimensions(Read32(data + 20), Read32(data + 24), Read32(data + 40)) ||
        !SetVkFormat(Read32(data + 12))) return false;

    const int indexEnd = 80 + levels * 24;
    if (size < indexEnd) return false;
    const uint32_t kvOffset = Read32(data + 56), kvLength = Read32(data + 60);
    if (kvLength && (kvOffset < static_cast<uint32_t>(indexEnd) || kvOffset > static_cast<uint32_t>(size) ||
        kvLength > size - kvOffset || !ReadMetadata(data + kvOffset, kvLength, false))) return false;

    // レベルインデックスの順序と実データの格納順序は異なる。
    for (int mip = 0; mip < levels; ++mip) {
        const uint8_t* entry = data + 80 + mip * 24;
        const uint32_t offset = Read32(entry);
        if (Read32(entry + 4) || Read32(entry + 12) || Read32(entry + 20) ||
            offset < static_cast<uint32_t>(indexEnd) || Read32(entry + 8) != LevelSize(mip) ||
            Read32(entry + 16) != LevelSize(mip) || !SetLevel(mip, offset, size)) return false;
    }
    return true;
}
