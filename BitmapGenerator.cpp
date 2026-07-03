/// This is not used just for debug....

#include <stdio.h>


///////////////// BMP Generator /////////////////
class BitmapGenerator{
  static inline void WriteUint(uint8_t *ptr,uint32_t value){
    ptr[0] = (value & 0xff);
    ptr[1] = ((value >> 8) & 0xff);
    ptr[2] = ((value >> 16) & 0xff);
    ptr[3] = ((value >> 24) & 0xff);
  }

public:
  static inline int GetBmp24FileSize(int width,int height){
    int byteCount = 3;

    // 4byte align
    int lineSize = (((width * byteCount) + 3) / 4 ) * 4;

    return (lineSize * height) + 54;
  }

  static void WriteBitmap24(uint8_t *dest,const uint8_t *src,
    int width,int height,bool srcHasAlpha)
  {
    int byteCount = 3;

    // 4byte align
    int lineSize = (((width * byteCount) + 3) / 4 ) * 4;
    int paddingSize = lineSize - (width * byteCount);
    //------- file header ------//
    dest[0] = 0x42;
    dest[1] = 0x4D;
    // bfSize
    WriteUint(dest + 2 ,  GetBmp24FileSize(width,height) );
    // bfReserved 1/2
    dest[6] = dest[7] = dest[8] =dest[9] =0;
    // bfOffBits
    WriteUint(dest + 10 ,54);
    //----- info header -----//
    // bcSize
    WriteUint(dest+14,40);
    // bcWidth
    WriteUint(dest+18,width);
    // bcHeight
    WriteUint(dest+22,height);
    // bcPlanes
    dest[26] =1;dest[27]=0;
    //bcBitCount
    dest[28] = byteCount * 8;dest[29]=0;
    // biCompression/ biSizeImage/biXPixPerMeter/biYPixPerMeter/biClrUsed/biCirImportant
    for(int i=30;i<54;++i){
      dest[i] = 0;
    }
    dest += 54;
  
    for(int y=0;y<height;++y){
      for(int x=0;x<height;++x){
        // RGB -> BGR
        dest[0] = src[2];
        dest[1] = src[1];
        dest[2] = src[0];
        dest += 3;
        // Skip Alpha
        if(srcHasAlpha){
          src += 4;
        }else{
          src += 3;
        }
        // padding
        for(int i=0;i<paddingSize;++i){
          *dest = 0;
          ++dest;
        }
      }
    }
  }
};
