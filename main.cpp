#include <stdio.h>

# ifdef __EMSCRIPTEN__
# include <emscripten.h>
# else
# define EMSCRIPTEN_KEEPALIVE
# endif

#ifdef __cplusplus
#define EXTERN_C extern "C"
#else
#define EXTERN_C
#endif

#include "3rdParty/astc_decomp/astc_decomp.h"



class astc_header
{
public:

    uint8_t block_x;
    uint8_t block_y;
    uint8_t block_z;
    uint32_t dim_x;//3bytes
    uint32_t dim_y;
    uint32_t dim_z;

    inline static bool isASTCMagicHeader(const uint8_t *ptr){
        if(ptr[0] == 0x13 && ptr[1] == 0xAB && ptr[2] == 0xA1 && ptr[3] == 0x5C ){
            return true;
        }
        return false; 
    }

    inline void read(const uint8_t *ptr){
        this->block_x = ptr[4];
        this->block_y = ptr[5];
        this->block_z = ptr[6];
        this->dim_x = ( (uint32_t)ptr[7] ) | ( (uint32_t)ptr[8] << 8) | ( (uint32_t)ptr[9]<< 16);
        this->dim_y = ( (uint32_t)ptr[10] ) | ( (uint32_t)ptr[11] << 8) | ( (uint32_t)ptr[12]<< 16);
        this->dim_z = ( (uint32_t)ptr[13] ) | ( (uint32_t)ptr[14] << 8) | ( (uint32_t)ptr[15]<< 16);
    }
};

class img_info{
public:
    astc_header astc_info;
    int imgBodyOffset;

    int getWidth(){
        return astc_info.dim_x;
    }
    int getHeight(){
        return astc_info.dim_y;
    }

};



static uint8_t *s_heapBuffer = NULL;
static uint8_t *s_bufferA=NULL;
static uint8_t *s_bufferB=NULL;
static uint8_t s_buffer_is_A = 1;
static img_info s_current_img_info;



inline void CopyDatasAsUint32(uint32_t *dst,const uint32_t *src,int num){
    for(int i=0;i<num;++i){
        *dst = *src;
        ++dst;
        ++src;
    }
}

// astc block write
void CopyImageBlock(uint8_t *dest , const uint8_t* src,
  int offsetX,int offsetY,
  int img_w,int img_h,int block_w,int block_h,
  int byteRate)
{
  int writeOffset=(offsetX * byteRate) + (offsetY * img_w * byteRate);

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
    CopyDatasAsUint32( reinterpret_cast<uint32_t*>(dest), reinterpret_cast<const uint32_t*>(src), xNum );
    //memcpy(dest,src, byteRate * xNum );
    src += (block_w * byteRate);
    dest += (img_w * byteRate);
  }
}

void DecodeAstc(const astc_header &info,uint8_t *dest,const uint8_t *srcData){
    uint8_t decompBuffer[12*12*4];
    int idx = 0;
    for(int yPos=0;yPos < info.dim_y; yPos += info.block_y){
        for(int xPos = 0;xPos < info.dim_x; xPos += info.block_x ){
            bool block = basisu::astc::decompress(decompBuffer,srcData,false,
                info.block_x,info.block_y);
                srcData += 16;
            if(block){
                CopyImageBlock( dest,decompBuffer,
                     xPos, yPos,
                     info.dim_x,info.dim_y,info.block_x,info.block_y,
                     4 );
            }
        }
    }
}
///////////////// BMP Generator /////////////////
class BitmapGenerator{
  static inline void WriteUint(uint8_t *ptr,uint32_t value){
    ptr[0] = (value & 0xff);
    ptr[1] = ((value >> 8) & 0xff);
    ptr[2] = ((value >> 16) & 0xff);
    ptr[3] = ((value >> 24) & 0xff);
  }

public:
  static int GetBmp24FileSize(int width,int height){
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
///////////////// Base 64 /////////////////////
class Base64Encoder{
    static constexpr uint8_t sBase64EncodingTable[] = {
        'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M',
        'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z',
        'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm',
        'n', 'o', 'p', 'q', 'r', 's', 't', 'u', 'v', 'w', 'x', 'y', 'z',
        '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', '+', '/'
    };
public:
    static inline int GetBase64EncodeDestSize(int srcSize){
        return 4 * ( (srcSize + 2) / 3 );
    }


    static void Base64Encode(uint8_t* dest,const uint8_t* source,int srcSize){
        int i=0;
        int index[4];
        if(srcSize>2){
            for(i=0;i<srcSize-2; i+=3){
                // 0
                index[0] = (*source >> 2) & 0x3F;
                // 1
                index[1] = ((*source & 0x3) << 4);
                ++source;
                index[1] |= ((int)(*source & 0xF0) >> 4);                            
                // 2
                index[2] = ((*source & 0xF) << 2);            
                ++source;
                index[2] |= ((int)(*source & 0xC0) >> 6);                
                // 3
                index[3]=*source & 0x3F;
                ++ source;
                // write
                *dest = sBase64EncodingTable[index[0]];
                ++dest;
                *dest = sBase64EncodingTable[index[1]];
                ++dest;
                *dest = sBase64EncodingTable[index[2]];
                ++dest;
                *dest = sBase64EncodingTable[ index[3] ]; 
                ++dest;
            }
        }

        if (i < srcSize) {
            *dest = sBase64EncodingTable[( *source >> 2) & 0x3F];
            ++dest;
            if (i == (srcSize - 1)) {
                *dest = sBase64EncodingTable[((*source & 0x3) << 4)];
                ++dest;
                *dest = '=';
                ++dest;
            } else {
                index[0] = ((*source & 0x3) << 4) ;
                ++source;
                index[0] |= ((int)(*source & 0xF0) >> 4);
                *dest = sBase64EncodingTable[index[0]];
                ++dest;
                *dest = sBase64EncodingTable[((*source & 0xF) << 2)];
                ++dest;
            }
            *dest = '=';
            ++dest;
        }
        *dest = '\0';
    }
};
//
void SwapBuffer(uint8_t **output,uint8_t **input){

    if(s_buffer_is_A){
        *input = s_bufferA;
        *output = s_bufferB;
    }else{
        *input = s_bufferB;
        *output = s_bufferA;
    }
    s_buffer_is_A = !s_buffer_is_A;
}

// ------- emscripten output ------- //
EXTERN_C void EMSCRIPTEN_KEEPALIVE imgExtInitializeBuffer(){
    const int dataSize = 64 * 1024 * 1024;
    s_heapBuffer = (uint8_t*)malloc( dataSize * 2 );

    s_bufferA = s_heapBuffer;
    s_bufferB = s_bufferA + (dataSize);
    // emscripten_run_script("alert('Hello from WebAssembly!');");
}

EXTERN_C void EMSCRIPTEN_KEEPALIVE imgExgtDestroyBuffer(uint8_t* ptr){
    free(s_heapBuffer);
}

// write to buffer
EXTERN_C uint8_t* EMSCRIPTEN_KEEPALIVE imgExtGetWritePtr(){
    s_buffer_is_A = true;
    return s_bufferA;
}


EXTERN_C bool EMSCRIPTEN_KEEPALIVE imgExtReadImageHeader(const uint8_t* ptr){
    // astc header
    if( astc_header::isASTCMagicHeader(ptr) ){
        s_current_img_info.astc_info.read(ptr);
        return true;
    }
    return false;
}

EXTERN_C void* EMSCRIPTEN_KEEPALIVE imgExtDecodeImage(){
    uint8_t *input , *output;
    SwapBuffer(&output,&input);
    DecodeAstc( s_current_img_info.astc_info,output,input);
    return output;
}


EXTERN_C int EMSCRIPTEN_KEEPALIVE imgExtGetBmpFileSize(){
    return BitmapGenerator::GetBmp24FileSize(s_current_img_info.getWidth(),s_current_img_info.getHeight());
}

EXTERN_C void* EMSCRIPTEN_KEEPALIVE imgExtToBmpFile(){
    uint8_t *input , *output;
    SwapBuffer(&output,&input);

    BitmapGenerator::WriteBitmap24(output,input,
        s_current_img_info.getWidth(),s_current_img_info.getHeight(),true);
    return output;
}


EXTERN_C int EMSCRIPTEN_KEEPALIVE imgExtGetCurrentImgWidth(){
    return s_current_img_info.getWidth();
}

EXTERN_C int EMSCRIPTEN_KEEPALIVE imgExtGetCurrentImgHeight(){
    return s_current_img_info.getHeight();
}

// BASE64
EXTERN_C int EMSCRIPTEN_KEEPALIVE imgExtBase64Size(int srcSize){
    return Base64Encoder::GetBase64EncodeDestSize(srcSize);
}

EXTERN_C uint8_t* EMSCRIPTEN_KEEPALIVE imgExtBase64Execute(int srcSize){
    uint8_t *input , *output;
    SwapBuffer(&output,&input);
    Base64Encoder::Base64Encode(output,input,srcSize);
    return output;
}
