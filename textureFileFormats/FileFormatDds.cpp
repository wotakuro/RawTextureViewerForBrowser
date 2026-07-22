#include <stdio.h>
#include "FileFormatDds.h"
#include "../DataUtility.h"


void FileFormatDds::LoadHeader(const void *ptr){
    const uint8_t *data = reinterpret_cast<const uint8_t*> (ptr);
}

int FileFormatDds::WriteBodyData(int mipLevel,const void *src,int srcSize,void *dst,int dst_max) const { 
    return 0;
}



