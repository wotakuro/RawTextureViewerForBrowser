#ifndef FILE_FORMAT_DDS_H
#define FILE_FORMAT_DDS_H

#include <stdio.h>
#include "IFileFormat.h"


class FileFormatDds : public IFileFormat
{
private:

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
    
    int GetMipLevelNum() override{
        return 1;
    }
};

#endif