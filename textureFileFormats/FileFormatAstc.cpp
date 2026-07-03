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

    return 0;
}



