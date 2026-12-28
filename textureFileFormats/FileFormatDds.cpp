#include "FileFormatDds.h"

bool FileFormatDds::LoadHeader(const uint8_t* data, int size) {
    // DDS_MAGIC + DDS_HEADER。キューブマップとボリュームは対象外。
    if (size < 128 || Read32(data + 4) != 124 || Read32(data + 76) != 32 ||
        Read32(data + 24) > 1 || (Read32(data + 112) & 0x200200)) return false;
    if (!SetDimensions(Read32(data + 16), Read32(data + 12), Read32(data + 28))) return false;

    int offset = 128;
    const uint32_t flags = Read32(data + 80);
    const uint8_t* fourCC = data + 84;
    if (flags & 4) {
        if (std::memcmp(fourCC, "DX10", 4) == 0) {
            if (size < 148 || Read32(data + 132) != 3 || (Read32(data + 136) & 4) ||
                Read32(data + 140) != 1) return false;
            offset = 148;
            switch (Read32(data + 128)) {
                case 28: case 29: SetFormat(TextureRGBA8, Read32(data + 128) == 29); break;
                case 87: case 91: SetFormat(TextureBGRA8, Read32(data + 128) == 91); break;
                case 70: case 71: case 72: SetFormat(TextureDXT1, Read32(data + 128) == 72); break;
                case 73: case 74: case 75: SetFormat(TextureDXT3, Read32(data + 128) == 75); break;
                case 76: case 77: case 78: SetFormat(TextureDXT5, Read32(data + 128) == 78); break;
                case 97: case 98: case 99: SetFormat(TextureBC7, Read32(data + 128) == 99); break;
                default: return false;
            }
        } else if (std::memcmp(fourCC, "DXT1", 4) == 0) {
            SetFormat(TextureDXT1);
        } else if (std::memcmp(fourCC, "DXT3", 4) == 0) {
            SetFormat(TextureDXT3);
        } else if (std::memcmp(fourCC, "DXT5", 4) == 0) {
            SetFormat(TextureDXT5);
        } else {
            return false;
        }
    } else {
        if (!(flags & 0x40) || Read32(data + 88) != 32 || Read32(data + 96) != 0xff00 ||
            Read32(data + 104) != 0xff000000) return false;
        const uint32_t red = Read32(data + 92), blue = Read32(data + 100);
        if (red == 0xff && blue == 0xff0000) SetFormat(TextureRGBA8);
        else if (red == 0xff0000 && blue == 0xff) SetFormat(TextureBGRA8);
        else return false;
    }
    if (blockBytes == 4 && (Read32(data + 8) & 8) && Read32(data + 20) != width * 4u) return false;
    for (int mip = 0; mip < levels; ++mip) {
        if (!SetLevel(mip, offset, size)) return false;
        offset += LevelSize(mip);
    }
    return true;
}
