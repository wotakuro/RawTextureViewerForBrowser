#include "DataUtility.h"


#include "3rdParty/astc_decomp/astc_decomp.h"


// astc block write
void DataUtility::CopyImageBlock(uint8_t *dest , const uint8_t* src,
    int offsetX,int offsetY,
    int img_w,int img_h,int block_w,int block_h,
    int bytePerPixel)
{
    int writeOffset=(offsetX * bytePerPixel) + (offsetY * img_w * bytePerPixel);

    dest = dest + writeOffset;

    int xNum = block_w;
    if(offsetX + xNum > block_w){
        xNum = img_w - offsetX;
    }
    int yNum = block_h;
    if(offsetY + yNum > block_h){
        yNum = img_h - offsetY;
    }

    for(int y=0;y<yNum;++y){
        DataUtility::CopyDatasAsUint32( reinterpret_cast<uint32_t*>(dest), reinterpret_cast<const uint32_t*>(src), xNum );
        src += (block_w * bytePerPixel);
        dest += (img_w * bytePerPixel);
    }
}

void DataUtility::DecodeAstc(int width,int height,int reductionX,int reductionY,
    int block_x,int block_y,uint8_t *dest,const uint8_t *srcData){
    uint8_t decompBuffer[12*12*4];
    int idx = 0;
    for(int yPos=0;yPos < height; yPos += block_y){
        for(int xPos = 0;xPos < width; xPos += block_x ){
            bool block = basisu::astc::decompress(decompBuffer,srcData,false,
                block_x,block_y);
                srcData += 16;
            if(block){
                DataUtility::CopyImageBlock( dest,decompBuffer,
                     xPos, yPos,
                     width,height,block_x,block_y,
                     4 );
            }
        }
    }
}