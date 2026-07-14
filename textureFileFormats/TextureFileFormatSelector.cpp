#include "TextureFileFormatSelector.h"
#include "FileFormatAstc.h"
#include <new>

#include <stdio.h>

uint32_t TextureFileFormatSelector::buffer[48];


IFileFormat* TextureFileFormatSelector::CreateFileFormat(const void *src){
    const uint8_t *data = reinterpret_cast<const uint8_t*>(src);

    // printf("size %zu %zu \n",sizeof(buffer),sizeof(FileFormatAstc));
    if( FileFormatAstc::ValidateSignature(data) ){
        if(sizeof(buffer) >= sizeof(FileFormatAstc)){
            return new(buffer) FileFormatAstc();
        }
    }
    return nullptr;
}

void TextureFileFormatSelector::DestroyFileFormat(IFileFormat *format){
    format->Destroy();
}