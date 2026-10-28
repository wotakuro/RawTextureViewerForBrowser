#ifndef FILE_FORMAT_DDS_H
#define FILE_FORMAT_DDS_H

#include <stdio.h>
#include "IFileFormat.h"


class FileFormatDds : public IFileFormat
{
private:
    // DXGIのFormat
    enum class DXGI_FORMAT : uint32_t
    {
        DXGI_FORMAT_BC1_TYPELESS = 70,
        DXGI_FORMAT_BC1_UNORM = 71,
        DXGI_FORMAT_BC1_UNORM_SRGB = 72,
        DXGI_FORMAT_BC2_TYPELESS = 73,
        DXGI_FORMAT_BC2_UNORM = 74,
        DXGI_FORMAT_BC2_UNORM_SRGB = 75,
        DXGI_FORMAT_BC3_TYPELESS = 76,
        DXGI_FORMAT_BC3_UNORM = 77,
        DXGI_FORMAT_BC3_UNORM_SRGB = 78,
        DXGI_FORMAT_BC4_TYPELESS = 79,
        DXGI_FORMAT_BC4_UNORM = 80,
        DXGI_FORMAT_BC4_SNORM = 81,
        DXGI_FORMAT_BC5_TYPELESS = 82,
        DXGI_FORMAT_BC5_UNORM = 83,
        DXGI_FORMAT_BC5_SNORM = 84,
        DXGI_FORMAT_BC6H_TYPELESS = 94,
        DXGI_FORMAT_BC6H_UF16 = 95,
        DXGI_FORMAT_BC6H_SF16 = 96,
        DXGI_FORMAT_BC7_TYPELESS = 97,
        DXGI_FORMAT_BC7_UNORM = 98,
        DXGI_FORMAT_BC7_UNORM_SRGB = 99,
    };

    // DdsFourCCの値
    enum class DdsFourCC :uint32_t
    {
        DX10 = 0x30315844,
        DXT1 = 0x31545844,
        DXT5 = 0x35545844,
    };


    uint32_t dwSize;
    uint32_t dwFlag;
    uint32_t dwHeight;
    uint32_t dwWidth;
    uint32_t dwPitchOrLinearSize;
    uint32_t dwDepth;
    uint32_t dwMipMapCount;
    uint32_t dwReserved1[11];
    // ddspf
    uint32_t ddspf_dwSize;
    uint32_t ddspf_dwFlags;
    uint32_t ddspf_dwFourCC;
    uint32_t ddspf_dwRGBBitCount;
    uint32_t ddspf_dwRBitMask;
    uint32_t ddspf_dwGBitMask;
    uint32_t ddspf_dwBBitMask;
    uint32_t ddspf_dwABitMask;
    uint32_t dwCaps;
    uint32_t dwCaps2;
    uint32_t dwCaps3;
    uint32_t dwCaps4;
    uint32_t dwReserved2;
    // DXT10拡張
    uint32_t dxt10_dxgiFormat;
    uint32_t dxt10_resourceDimension;
    uint32_t dxt10_miscFlag;
    uint32_t dxt10_arraySize;
    uint32_t dxt10_miscFlags2;
    bool hasDxt10Extention;
public:

    inline static bool ValidateSignature(const uint8_t *ptr){
        if(ptr[0] == 0x44 && ptr[1] == 0x44 && ptr[2] == 0x53 && ptr[3] == 0x20){
            return true;
        }
        return false; 
    }

    void LoadHeader(const void *ptr) override;

    IFileFormat::TextureFormat GetFormat(int *p1,int *p2)const override{
        return IFileFormat::TextureFormat::TextureASTC;
    }
    
    int WriteBodyData(int mipLevel,const void *src,int srcSize,void *dst,int dst_max)const override;
    int GetWidth()const override{
        return 0;
    }
    int GetHeight()const override{
        return 0;
    }
    void Destroy() override{
    }
    
    int GetMipLevelNum() const override{
        return 1;
    }
    
    bool IsLinearColor()const override{
        return false;
    }

};

#endif