#include "TextureFileFormatSelector.h"
#include "FileFormatAstc.h"
#include "FileFormatDds.h"
#include "FileFormatKtx.h"
#include <new>

#include <stdio.h>

uint32_t TextureFileFormatSelector::buffer[48];

#define NEW_WITH_BUFFER(Type) \
    if (sizeof(buffer) >= sizeof(Type)) { \
        return new (buffer) Type(); \
    }

IFileFormat* TextureFileFormatSelector::CreateFileFormat(const void *src){
    const uint8_t *data = reinterpret_cast<const uint8_t*>(src);

    // printf("size %zu %zu \n",sizeof(buffer),sizeof(FileFormatAstc));
    if( FileFormatAstc::ValidateSignature(data) ){
        NEW_WITH_BUFFER(FileFormatAstc);
    }
    else if( FileFormatDds::ValidateSignature(data) ){
        NEW_WITH_BUFFER(FileFormatDds);
    }
    else if( FileFormatKtx::ValidateSignature(data) ){
        NEW_WITH_BUFFER(FileFormatKtx);
    }
    return nullptr;
}

void TextureFileFormatSelector::DestroyFileFormat(IFileFormat *format){
    format->Destroy();
}