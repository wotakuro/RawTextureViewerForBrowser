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

void DataUtility::PickupBlockPixel(const uint8_t *src,uint8_t *dst,int x,int y,
    int block_w,int block_h,int bytePerPixel){
        src += (x * bytePerPixel ) + (block_w * y * bytePerPixel);
        for(int i=0;i<bytePerPixel;++i){
            *dst = *src;
            ++src;
            ++dst;
        }
}


void DataUtility::CopyWithReductionImageBlock(uint8_t *dest , const uint8_t* src,
    int offsetX,int offsetY,
    int img_w,int img_h,int block_w,int block_h,
    int bytePerPixel,
    int reductionX,int reductionY){
    
    if(reductionX <= 1 && reductionY <=1 ){
        CopyImageBlock(dest , src,
            offsetX,offsetY,
            img_w,img_h,block_w,block_h,
            bytePerPixel);
        return;
    }
    
    int xNum = block_w;
    if(offsetX + xNum > block_w){
        xNum = img_w - offsetX;
    }
    int yNum = block_h;
    if(offsetY + yNum > block_h){
        yNum = img_h - offsetY;
    }
    int dstImgWidth = (img_w + reductionX -1)/ reductionX;

    int writeOffset=( (offsetX / reductionX) * bytePerPixel) + 
        ( (offsetY / reductionY ) * dstImgWidth * bytePerPixel);

    dest = dest + writeOffset;

    uint16_t pixelAddParam[4];
    uint8_t decompBuffer[4];

    for(int y =0; y<yNum;y += reductionY){
        for(int x=0;x<xNum;x += reductionX){
            int pixelCount = 0;
            int overwriteParam = 0;
            for(int i=0;i<4;++i){
                pixelAddParam[i] = 0;
            }
            if( (offsetX + x) % reductionX != 0 ){
                overwriteParam += 1;
            }
            if( (offsetY + y) % reductionY != 0 ){
                overwriteParam += 2;
            }
            // reduction単位での実行
            for(int i=0;i<reductionY;++i){
                for(int j=0;j<reductionX;++j){
                    if(x + j >= xNum){
                        continue;
                    }
                    if(y + i >= yNum){
                        continue;
                    }
                    PickupBlockPixel(src,decompBuffer,
                        x + j , y +i,
                        block_w,block_h,bytePerPixel);
                    pixelCount ++;
                    for(int i=0;i<bytePerPixel;++i){
                        pixelAddParam[i] += decompBuffer[i];
                    }
                }
            }
            // write pixelData
            for(int i=0;i<bytePerPixel;++i){
                *dest = static_cast<uint8_t>(pixelAddParam[i] / pixelCount);
                ++dest;
            }
        }
    }



}

void DataUtility::YFlipRGBAImage(uint8_t *dest , const uint8_t* src,int width ,int height){
    uint32_t *dstHead = reinterpret_cast<uint32_t*>(dest);
    const uint32_t *currentSrc = reinterpret_cast<const uint32_t*>(src);
    for(int y=0;y<height;++y){
        uint32_t *currentDst = dstHead + (height-y-1) * width;
        for(int x=0;x<width;++x){
            *currentDst = *currentSrc;
            ++currentSrc;
            ++currentDst;
        }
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
                DataUtility::CopyWithReductionImageBlock( dest,decompBuffer,
                     xPos, yPos,
                     width,height,block_x,block_y,
                     4 ,
                    reductionX , reductionY );
            }
        }
    }
}