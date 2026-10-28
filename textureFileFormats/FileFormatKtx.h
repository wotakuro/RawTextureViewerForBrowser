#ifndef FILE_FORMAT_KTX_H
#define FILE_FORMAT_KTX_H

#include <stdio.h>
#include "IFileFormat.h"


class FileFormatKtx : public IFileFormat
{
private:
    enum class KtxGlIntegerFormat : uint32_t
    {
        // --- ETC ---
        // アルファなし ETC2
        GL_COMPRESSED_RGB8_ETC2 = 0x9274,
        // sRGBアルファなし ETC2
        GL_COMPRESSED_SRGB8_ETC2 = 0x9275,
        // アルファ付き ETC2
        GL_COMPRESSED_RGBA8_ETC2_EAC = 0x9278,
        // sRGB アルファ付き ETC2
        GL_COMPRESSED_SRGB8_ALPHA8_ETC2_EAC = 0x9279,
        // 1bitアルファETC2
        GL_COMPRESSED_RGB8_PUNCHTHROUGH_ALPHA1_ETC2 = 0x9276,
        // sRGB 1bitアルファETC2
        GL_COMPRESSED_SRGB8_PUNCHTHROUGH_ALPHA1_ETC2 = 0x9277,
        // ETC1圧縮
        GL_ETC1_RGB8_OES = 0x8D64,

        // --- ASTC Linear ---
        COMPRESSED_RGBA_ASTC_4x4_KHR = 0x93B0,
        COMPRESSED_RGBA_ASTC_5x4_KHR = 0x93B1,
        COMPRESSED_RGBA_ASTC_5x5_KHR = 0x93B2,
        COMPRESSED_RGBA_ASTC_6x5_KHR = 0x93B3,
        COMPRESSED_RGBA_ASTC_6x6_KHR = 0x93B4,
        COMPRESSED_RGBA_ASTC_8x5_KHR = 0x93B5,
        COMPRESSED_RGBA_ASTC_8x6_KHR = 0x93B6,
        COMPRESSED_RGBA_ASTC_8x8_KHR = 0x93B7,
        COMPRESSED_RGBA_ASTC_10x5_KHR = 0x93B8,
        COMPRESSED_RGBA_ASTC_10x6_KHR = 0x93B9,
        COMPRESSED_RGBA_ASTC_10x8_KHR = 0x93BA,
        COMPRESSED_RGBA_ASTC_10x10_KHR = 0x93BB,
        COMPRESSED_RGBA_ASTC_12x10_KHR = 0x93BC,
        COMPRESSED_RGBA_ASTC_12x12_KHR = 0x93BD,

        // --- ASTC sRGB ---
        COMPRESSED_SRGB8_ALPHA8_ASTC_4x4_KHR = 0x93D0,
        COMPRESSED_SRGB8_ALPHA8_ASTC_5x4_KHR = 0x93D1,
        COMPRESSED_SRGB8_ALPHA8_ASTC_5x5_KHR = 0x93D2,
        COMPRESSED_SRGB8_ALPHA8_ASTC_6x5_KHR = 0x93D3,
        COMPRESSED_SRGB8_ALPHA8_ASTC_6x6_KHR = 0x93D4,
        COMPRESSED_SRGB8_ALPHA8_ASTC_8x5_KHR = 0x93D5,
        COMPRESSED_SRGB8_ALPHA8_ASTC_8x6_KHR = 0x93D6,
        COMPRESSED_SRGB8_ALPHA8_ASTC_8x8_KHR = 0x93D7,
        COMPRESSED_SRGB8_ALPHA8_ASTC_10x5_KHR = 0x93D8,
        COMPRESSED_SRGB8_ALPHA8_ASTC_10x6_KHR = 0x93D9,
        COMPRESSED_SRGB8_ALPHA8_ASTC_10x8_KHR = 0x93DA,
        COMPRESSED_SRGB8_ALPHA8_ASTC_10x10_KHR = 0x93DB,
        COMPRESSED_SRGB8_ALPHA8_ASTC_12x10_KHR = 0x93DC,
        COMPRESSED_SRGB8_ALPHA8_ASTC_12x12_KHR = 0x93DD,

        // --- BC ---
        COMPRESSED_RGBA_S3TC_DXT1_EXT = 0x83F1,
        COMPRESSED_RGBA_S3TC_DXT3_EXT = 0x83F2,
        COMPRESSED_RGBA_S3TC_DXT5_EXT = 0x83F3,
        COMPRESSED_RED_RGTC1 = 0x8DBB,
        COMPRESSED_RG_RGTC2 = 0x8DBD,
        COMPRESSED_RGB_BPTC_UNSIGNED_FLOAT = 0x8E8F,
        COMPRESSED_RGBA_BPTC_UNORM = 0x8E8C
    };

    enum class KtxBaseInternalFormat : uint32_t
    {
        RED = 0x1903,
        GL_ALPHA = 0x1906,
        RGB = 0x1907,
        RGBA = 0x1908,
        RG = 0x8227,
        LUMINANCE = 0x1909,
        LUMINANCE_ALPHA = 0x190A
    };

    // エンディアン　0x04030201ならリトルエンディアン
    uint32_t endianness;
    // 圧縮テクスチャなら0
    uint32_t glType;
    // 圧縮テクスチャデータなら1
    uint32_t glTypeSize;
    // 圧縮テクスチャなら 0
    uint32_t glFormat;
    // GLでの値 GL_COMPRESSED_RGB8_ETC2等
    int glInternalFormat;
    // GLでのピクセルの扱い GL_RGB等
    uint32_t glBaseInternalFormat;
    // ピクセル幅
    uint32_t pixelWidth;
    // ピクセル高さ
    uint32_t pixelHeight;
    // ピクセル深度
    uint32_t pixelDepth;
    // Texture配列数
    uint32_t numberOfArrayElements;
    // Face数
    uint32_t numberOfFaces;
    // みっぷマップ数
    uint32_t numberOfMipmapLevels;
    // 実データへのオフセット
    uint32_t bytesOfKeyValueData;

public:

    inline static bool ValidateSignature(const uint8_t *ptr){
        if(ptr[0] == 0xAB && ptr[1] == 0x4B && ptr[2] == 0x54 && ptr[3] == 0x58 &&
                ptr[4] == 0x20 && ptr[5] == 0x31 && ptr[6] == 0x31 && ptr[7] == 0xBB &&
                ptr[8] == 0x0D && ptr[9] == 0x0A && ptr[10] == 0x1A && ptr[11] == 0x0A)
        {
            return true;
        }
        return false; 
    }

    void LoadHeader(const void *ptr) override;

    IFileFormat::TextureFormat GetFormat(int *p1,int *p2)const override;
    
    int WriteBodyData(int mipLevel,const void *src,int srcSize,void *dst,int dst_max)const override;
    int GetWidth()const override{
        return pixelWidth;
    }
    int GetHeight()const override{
        return pixelHeight;
    }
    void Destroy() override{
    }
    
    int GetMipLevelNum()const override{
        return 1;
    }
    bool IsLinearColor()const override{
        return false;
    }
};

#endif