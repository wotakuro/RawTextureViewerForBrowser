#pragma once
#include "IFileFormat.h"

class TextureFileFormatSelector {
public:
    static IFileFormat* CreateFileFormat(const uint8_t* data, int size);
};
