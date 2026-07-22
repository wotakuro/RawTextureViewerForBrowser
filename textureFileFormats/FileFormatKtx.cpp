#include <stdio.h>
#include "FileFormatKtx.h"
#include "../DataUtility.h"


void FileFormatKtx::LoadHeader(const void *ptr){
    const uint8_t *data = reinterpret_cast<const uint8_t*> (ptr);
}

int FileFormatKtx::WriteBodyData(int mipLevel,const void *src,int srcSize,void *dst,int dst_max) const { 
    return 0;
}



