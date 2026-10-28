#include <stdio.h>
#include "FileFormatKtx.h"
#include "../DataUtility.h"


void FileFormatKtx::LoadHeader(const void *ptr){
    const uint32_t *uintPtr = reinterpret_cast<const uint32_t*> (ptr);
    const int *intPtr = reinterpret_cast<const int*> (ptr);

    this->endianness = uintPtr[3];
    this->glType = uintPtr[4];
    this->glTypeSize = uintPtr[5];
    this->glFormat = uintPtr[6];
    this->glInternalFormat = intPtr[7];
    this->glBaseInternalFormat = uintPtr[8];
    this->pixelWidth = uintPtr[9];
    this->pixelHeight = uintPtr[10];
    this->pixelDepth = uintPtr[11];
    this->numberOfArrayElements = uintPtr[12];
    this->numberOfFaces = uintPtr[13];
    this->numberOfMipmapLevels = uintPtr[14];
    this->bytesOfKeyValueData = uintPtr[15];
    
    bool shouldSwap = ((this->endianness == 0x04030201U) != DataUtility::IsLittleEndian() );

    if(shouldSwap){
        DataUtility::SwapEndian4Byte(&this->glType );
        DataUtility::SwapEndian4Byte(&this->glTypeSize );
        DataUtility::SwapEndian4Byte(&this->glFormat );
        DataUtility::SwapEndian4Byte(&this->glInternalFormat );
        DataUtility::SwapEndian4Byte(&this->glBaseInternalFormat );
        DataUtility::SwapEndian4Byte(&this->pixelWidth );
        DataUtility::SwapEndian4Byte(&this->pixelHeight );
        DataUtility::SwapEndian4Byte(&this->pixelDepth );
        DataUtility::SwapEndian4Byte(&this->numberOfArrayElements );
        DataUtility::SwapEndian4Byte(&this->numberOfFaces );
        DataUtility::SwapEndian4Byte(&this->numberOfMipmapLevels );
        DataUtility::SwapEndian4Byte(&this->bytesOfKeyValueData);
    }

}

int FileFormatKtx::WriteBodyData(int mipLevel,const void *src,int srcSize,void *dst,int dst_max) const { 
    return 0;
}


IFileFormat::TextureFormat FileFormatKtx::GetFormat(int *p1,int *p2)const {
    IFileFormat::TextureFormat texFormat = IFileFormat::TextureFormat::TextureASTC;

    switch ( glInternalFormat ){
        case static_cast<int>( KtxGlIntegerFormat::GL_COMPRESSED_SRGB8_ETC2):
            *p1 = 0;
            return IFileFormat::TextureFormat::TextureETC2;
        case static_cast<int>( KtxGlIntegerFormat::GL_COMPRESSED_RGBA8_ETC2_EAC):
        case static_cast<int>( KtxGlIntegerFormat::GL_COMPRESSED_SRGB8_ALPHA8_ETC2_EAC):
            *p1 = 8;
            return IFileFormat::TextureFormat::TextureETC2;
        case static_cast<int>( KtxGlIntegerFormat::GL_COMPRESSED_RGB8_PUNCHTHROUGH_ALPHA1_ETC2):
        case static_cast<int>( KtxGlIntegerFormat::GL_COMPRESSED_SRGB8_PUNCHTHROUGH_ALPHA1_ETC2):
            *p1 = 1;
            return IFileFormat::TextureFormat::TextureETC2;

        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_RGBA_ASTC_4x4_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_SRGB8_ALPHA8_ASTC_4x4_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_RGBA_ASTC_5x4_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_SRGB8_ALPHA8_ASTC_5x4_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_RGBA_ASTC_5x5_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_SRGB8_ALPHA8_ASTC_5x5_KHR):
        
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_RGBA_ASTC_6x5_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_SRGB8_ALPHA8_ASTC_6x5_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_RGBA_ASTC_6x6_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_SRGB8_ALPHA8_ASTC_6x6_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_RGBA_ASTC_8x5_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_SRGB8_ALPHA8_ASTC_8x5_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_RGBA_ASTC_8x6_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_SRGB8_ALPHA8_ASTC_8x6_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_RGBA_ASTC_8x8_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_SRGB8_ALPHA8_ASTC_8x8_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_RGBA_ASTC_10x5_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_SRGB8_ALPHA8_ASTC_10x5_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_RGBA_ASTC_10x6_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_SRGB8_ALPHA8_ASTC_10x6_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_RGBA_ASTC_10x8_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_SRGB8_ALPHA8_ASTC_10x8_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_RGBA_ASTC_10x10_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_SRGB8_ALPHA8_ASTC_10x10_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_RGBA_ASTC_12x10_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_SRGB8_ALPHA8_ASTC_12x10_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_RGBA_ASTC_12x12_KHR):
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_SRGB8_ALPHA8_ASTC_12x12_KHR):
            return IFileFormat::TextureFormat::TextureASTC;

        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_RGBA_S3TC_DXT1_EXT):
            return IFileFormat::TextureFormat::TextureDXT1;
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_RGBA_S3TC_DXT5_EXT):
            return IFileFormat::TextureFormat::TextureDXT5;
        case static_cast<int>( KtxGlIntegerFormat::COMPRESSED_RGBA_BPTC_UNORM):
            return IFileFormat::TextureFormat::TextureBC7;
    }

    return texFormat;
}



