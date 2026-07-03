#include "TextureFileFormatSelector.h"
#include "FileFormatAstc.h"
#include <new>

IFileFormat* TextureFileFormatSelector::CreateFileFormat(const void *src){
    const uint8_t *data = reinterpret_cast<const uint8_t*>(src);
    if( FileFormatAstc::ValidateSignature(data) ){
        if(sizeof(buffer) < sizeof(FileFormatAstc)){
            return new(buffer) FileFormatAstc();
        }
    }
    return nullptr;
}

void TextureFileFormatSelector::DestroyFileFormat(IFileFormat *format){
    format->Destroy();
}