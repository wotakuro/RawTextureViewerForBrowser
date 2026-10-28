#include "DataUtility.h"


#include "3rdParty/astc_decomp/astc_decomp.h"
#include "AIGenerated/BC7Decompressor.h"
#include "AIGenerated/DXTDecompressor.h"
#include "AIGenerated/ETC2Decompressor.h"

// astc block write
void DataUtility::CopyImageBlock(uint8_t *dest , const uint8_t* src,
    int offsetX,int offsetY,
    int img_w,int img_h,int block_w,int block_h)
{
    const int bytePerPixel = 4;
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

void DataUtility::CopyWithReductionImageBlock(uint8_t *dest , const uint8_t* src,
    int offsetX,int offsetY,
    int img_w,int img_h,int block_w,int block_h,
    int reductionX,int reductionY)
{
    const int bytePerPixel = 4;   
    if(reductionX <= 1 && reductionY <=1 ){
        CopyImageBlock(dest , src,
            offsetX,offsetY,
            img_w,img_h,block_w,block_h);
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
    int dstImgWidth = (img_w + reductionX - 1)/ reductionX;

    const uint32_t *currentSrc = reinterpret_cast<const uint32_t *>(src);


    const int startX = (reductionX / 2 - offsetX % reductionX + reductionX) % reductionX;
    const int startY = (reductionY / 2 - offsetY % reductionY + reductionY) % reductionY;

    for(int i = startY; i < yNum; i += reductionY){
        const int srcY = offsetY +i;
        for(int j=startX; j < xNum; j += reductionX ){
            const int srcX = offsetX + j;
            int destX = srcX / reductionX;
            int destY = srcY / reductionY;
            PickupBlockPixel(src,GetDestPixelPtr(dest,destX,destY,dstImgWidth),
                j,i,block_w,block_h);
        }
    }



}

void DataUtility::YFlipRGBAImage(uint8_t *dest , const uint8_t* src,int width ,int height)
{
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


// decode ASTC
void DataUtility::DecodeAstc(int width,int height,int reductionX,int reductionY,
    int block_x,int block_y,uint8_t *dest,const uint8_t *srcData)
{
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
                    reductionX , reductionY );
            }else{
                printf("DecodeASTC error %d x %d\n",xPos,yPos);
            }
        }
    }
}


void DataUtility::DecodeDXT1(int width,int height,int reductionX,int reductionY,uint8_t *dest,const uint8_t *srcData){
    uint8_t decompBuffer[4*4*4];
    for(int yPos=0;yPos < height; yPos += 4){
        for(int xPos = 0;xPos < width; xPos += 4 ){
            bool block = decompressDXT1(srcData,decompBuffer);
            srcData += 8;

            if(block){
                DataUtility::CopyWithReductionImageBlock( dest,decompBuffer,
                     xPos, yPos,
                     width,height, 4, 4,
                    reductionX , reductionY );
            }else{
                printf("DecodeDXT1 error %d x %d\n",xPos,yPos);
            }
        }
    }
}

void DataUtility::DecodeDXT5(int width,int height,int reductionX,int reductionY,uint8_t *dest,const uint8_t *srcData){
    uint8_t decompBuffer[4*4*4];
    for(int yPos=0;yPos < height; yPos += 4){
        for(int xPos = 0;xPos < width; xPos += 4 ){
            bool block = decompressDXT5(srcData,decompBuffer);
            srcData += 8;

            if(block){
                DataUtility::CopyWithReductionImageBlock( dest,decompBuffer,
                     xPos, yPos,
                     width,height, 4, 4,
                    reductionX , reductionY );
            }else{
                printf("DecodeDXT5 error %d x %d\n",xPos,yPos);
            }
        }
    }

}

void DataUtility::DecodeBC7(int width,int height,int reductionX,int reductionY,uint8_t *dest,const uint8_t *srcData){
    uint8_t decompBuffer[4*4*4];
    for(int yPos=0;yPos < height; yPos += 4){
        for(int xPos = 0;xPos < width; xPos += 4 ){
            bool block = decompressBC7(srcData,decompBuffer);
            srcData += 16;
            if(block){
                DataUtility::CopyWithReductionImageBlock( dest,decompBuffer,
                     xPos, yPos,
                     width,height, 4, 4,
                    reductionX , reductionY );
            }else{
                printf("DecodeBC7 error %d x %d\n",xPos,yPos);
            }
        }
    }

}

void DataUtility::DecodeETC2_RGB(int width,int height,int reductionX,int reductionY,uint8_t *dest,const uint8_t *srcData){
    uint8_t decompBuffer[4*4*4];

    for(int yPos=0;yPos < height; yPos += 4){
        for(int xPos = 0;xPos < width; xPos += 4 ){

            bool block = decompressETC2RGB(srcData,decompBuffer);
            srcData += 8;

            if(block){
                DataUtility::CopyWithReductionImageBlock( dest,decompBuffer,
                     xPos, yPos,
                     width,height, 4, 4,
                    reductionX , reductionY );
            }else{
                printf("Decode ETC2_RGB error %d x %d\n",xPos,yPos);
            }
        }
    }
}

void DataUtility::DecodeETC2_RGBA1(int width,int height,int reductionX,int reductionY,uint8_t *dest,const uint8_t *srcData){
    uint8_t decompBuffer[4*4*4];

    for(int yPos=0;yPos < height; yPos += 4){
        for(int xPos = 0;xPos < width; xPos += 4 ){
            bool block = decompressETC2RGBA1(srcData,decompBuffer);
            srcData += 8;
            if(block){
                DataUtility::CopyWithReductionImageBlock( dest,decompBuffer,
                     xPos, yPos,
                     width,height, 4, 4,
                    reductionX , reductionY );
            }else{
                printf("Decode ETC2_RGBA1 error %d x %d\n",xPos,yPos);
            }
        }
    }
}

void DataUtility::DecodeETC2_RGBA8(int width,int height,int reductionX,int reductionY,uint8_t *dest,const uint8_t *srcData){
    uint8_t decompBuffer[4*4*4];

    for(int yPos=0;yPos < height; yPos += 4){
        for(int xPos = 0;xPos < width; xPos += 4 ){
            bool block = decompressETC2RGBA8(srcData,decompBuffer);
            srcData += 8;
            if(block){
                DataUtility::CopyWithReductionImageBlock( dest,decompBuffer,
                     xPos, yPos,
                     width,height, 4, 4,
                    reductionX , reductionY );
            }else{
                printf("Decode ETC2_RGBA8 error %d x %d\n",xPos,yPos);
            }
        }
    }
}
