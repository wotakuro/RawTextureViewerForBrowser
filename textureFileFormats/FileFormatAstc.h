#ifndef FILE_FORMAT_ASTC_H
#define FILE_FORMAT_ASTC_H

#include <stdio.h>
#include "IFileFormat.h"


class FileFormatAstc : public IFileFormat
{
private:
    uint8_t block_x;
    uint8_t block_y;
    uint8_t block_z;
    uint32_t dim_x;//3bytes
    uint32_t dim_y;
    uint32_t dim_z;

public:

    inline static bool ValidateSignature(const uint8_t *ptr){
        if(ptr[0] == 0x13 && ptr[1] == 0xAB && ptr[2] == 0xA1 && ptr[3] == 0x5C ){
            return true;
        }
        return false; 
    }

    void LoadHeader(const void *ptr) override;

    IFileFormat::TextureFormat GetFormat(int *p1,int *p2)const override{
        *p1 = this->block_x;
        *p2 = this->block_y;
        return IFileFormat::TextureFormat::TextureASTC;
    }
    
    int WriteBodyData(int mipLevel,const void *src,int srcSize,void *dst,int dst_max)const override;
    int GetWidth()const override{
        return this->dim_x;
    }
    int GetHeight()const override{
        return this->dim_y;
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