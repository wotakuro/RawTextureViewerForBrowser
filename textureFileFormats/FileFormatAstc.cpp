#include <stdio.h>
#include "FileFormatAstc.h"
#include "../DataUtility.h"


void FileFormatAstc::LoadHeader(const void *ptr){
    const uint8_t *data = reinterpret_cast<const uint8_t*> (ptr);
    this->block_x = data[4];
    this->block_y = data[5];
    this->block_z = data[6];
    this->dim_x = ( (uint32_t)data[7] ) | ( (uint32_t)data[8] << 8) | ( (uint32_t)data[9]<< 16);
    this->dim_y = ( (uint32_t)data[10] ) | ( (uint32_t)data[11] << 8) | ( (uint32_t)data[12]<< 16);
    this->dim_z = ( (uint32_t)data[13] ) | ( (uint32_t)data[14] << 8) | ( (uint32_t)data[15]<< 16);
}

int FileFormatAstc::WriteBodyData(int mipLevel,const void *src,int srcSize,void *dst,int dst_max) const { 
    const int blockXnum = (this->dim_x + this->block_x -1 ) / block_x;
    const int blockYnum = (this->dim_y + this->block_y -1 ) / block_y;
    const uint64_t *srcHead = reinterpret_cast<const uint64_t*> (src) + 2;
    uint64_t *dstHead = reinterpret_cast<uint64_t*> (dst);

    int copyNum = blockXnum * blockYnum * 2;
    for(int i=0;i<copyNum;++i){
        *dstHead = *srcHead;
        ++srcHead;
        ++dstHead;
    }
    return 0;
}



