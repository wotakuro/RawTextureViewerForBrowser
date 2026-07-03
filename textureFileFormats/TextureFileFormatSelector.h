#ifndef TEXTURE_FILE_FORMAT_SELECTOR_H
#define TEXTURE_FILE_FORMAT_SELECTOR_H
#include <stdio.h>
#include "IFileFormat.h"

class TextureFileFormatSelector{
    static uint32_t buffer[48];
public:
    static IFileFormat* CreateFileFormat(const void *src);
    static void DestroyFileFormat(IFileFormat *format);
};
#endif