#include <stdio.h>

class DataUtility{
    // block write
    static void CopyImageBlock(uint8_t *dest , const uint8_t* src,
        int offsetX,int offsetY,
        int img_w,int img_h,int block_w,int block_h,
        int bytePerPixel);

    static void PickupBlockPixel(const uint8_t *src,uint8_t *dst,int x,int y,
        int block_w,int block_h,int bytePerPixel);

    static uint8_t* GetDestPixelPtr(uint8_t *dst,int destX,int destY,int destW,
        int bytePerPixel);

public :
    // Datacopy
    static inline void CopyDatasAsUint32(uint32_t *dst,const uint32_t *src,int num){
        for(int i=0;i<num;++i){
          *dst = *src;
          ++dst;
          ++src;
        }
    }

    static void CopyWithReductionImageBlock(uint8_t *dest , const uint8_t* src,
        int offsetX,int offsetY,
        int img_w,int img_h,int block_w,int block_h,
        int bytePerPixel,
        int reductionX,int reductionY);

    static void YFlipRGBAImage(uint8_t *dest , const uint8_t* src,int width ,int height);


    static void DecodeAstc(int width,int height,int reductionX,int reductionY,
        int block_x,int block_y,uint8_t *dest,const uint8_t *srcData);
    static void DecodeDXT1(int width,int height,int reductionX,int reductionY,uint8_t *dest,const uint8_t *srcData);
    static void DecodeDXT5();
    static void DecodeBC7();
    static void DecodeETC2_RGB();
    static void DecodeETC2_RGBA1();
    static void DecodeETC2_RGBA8();
};