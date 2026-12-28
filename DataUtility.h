#pragma once
#include "textureFileFormats/IFileFormat.h"

class DataUtility {
public:
    static bool Decode(const IFileFormat& file, int mip, int reductionX, int reductionY,
                       uint8_t* dest, const uint8_t* src);
    static void YFlipRGBAImage(uint8_t* dest, const uint8_t* src, int width, int height);
};
