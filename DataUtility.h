#include <stdio.h>

class DataUtility{
    // block write
    static void CopyImageBlock(uint8_t *dest , const uint8_t* src,
        int offsetX,int offsetY,
        int img_w,int img_h,int block_w,int block_h);

    static inline void PickupBlockPixel(const uint8_t *src,uint8_t *dst,int x,int y,
        int block_w,int block_h)
    {
        const uint32_t *srcPtr = reinterpret_cast<const uint32_t*>(src) + x + block_w *y;
        uint32_t *dstPtr = reinterpret_cast<uint32_t*>(dst);
        *dstPtr = *srcPtr;
    }


    static inline uint8_t* GetDestPixelPtr(uint8_t *dst,int destX,int destY,int destW){
        return dst + (destX * 4) + (destY * destW * 4);
    }

public :
    // Datacopy
    static inline void CopyDatasAsUint32(uint32_t *dst,const uint32_t *src,int num){
        for(int i=0;i<num;++i){
          *dst = *src;
          ++dst;
          ++src;
        }
    }

    static inline bool IsLittleEndian()
    {
        const uint16_t value = 0x0001;
        return *reinterpret_cast<const uint8_t*>(&value) == 0x01;
    }

    static inline void SwapEndian4Byte(void *data){
        uint8_t *ptr = reinterpret_cast<uint8_t*>(data);
        uint8_t tmp = ptr[0];
        ptr[0] = ptr[3];
        ptr[3] = tmp;
        tmp = ptr[1];
        ptr[1] = ptr[2];
        ptr[2] = tmp;
    }

    static void CopyWithReductionImageBlock(uint8_t *dest , const uint8_t* src,
        int offsetX,int offsetY,
        int img_w,int img_h,int block_w,int block_h,
        int reductionX,int reductionY);

    static void YFlipRGBAImage(uint8_t *dest , const uint8_t* src,int width ,int height);


    static void DecodeAstc(int width,int height,int reductionX,int reductionY,
        int block_x,int block_y,uint8_t *dest,const uint8_t *srcData);

    static void DecodeDXT1(int width,int height,int reductionX,int reductionY,uint8_t *dest,const uint8_t *srcData);
    static void DecodeDXT5(int width,int height,int reductionX,int reductionY,uint8_t *dest,const uint8_t *srcData);

    static void DecodeBC7(int width,int height,int reductionX,int reductionY,uint8_t *dest,const uint8_t *srcData);

    static void DecodeETC2_RGB(int width,int height,int reductionX,int reductionY,uint8_t *dest,const uint8_t *srcData);

    static void DecodeETC2_RGBA1(int width,int height,int reductionX,int reductionY,uint8_t *dest,const uint8_t *srcData);

    static void DecodeETC2_RGBA8(int width,int height,int reductionX,int reductionY,uint8_t *dest,const uint8_t *srcData);
};