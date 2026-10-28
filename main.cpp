#include <stdio.h>
#include <cstring>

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

#include "Base64Encoder.h"
#include "DataUtility.h"
#include "textureFileFormats/TextureFileFormatSelector.h"
#include "AIGenerated/PngWriter.h"


static uint8_t *s_heapBuffer = nullptr;
static uint8_t *s_bufferA = nullptr;
static uint8_t *s_bufferB = nullptr;
static uint8_t s_buffer_is_A = 1;
static IFileFormat *s_current_file = nullptr;

static int s_reductionX = 1;
static int s_reductionY = 1;

const int s_BufferSize = 64 * 1024 * 1024;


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
    s_heapBuffer = (uint8_t*)malloc( s_BufferSize * 2 );

    s_bufferA = s_heapBuffer;
    s_bufferB = s_bufferA + (s_BufferSize);
    // emscripten_run_script("alert('Hello from WebAssembly!');");
}

EXTERN_C void EMSCRIPTEN_KEEPALIVE imgExtDestroyBuffer(uint8_t* ptr){
    free(s_heapBuffer);
}

// write to buffer
EXTERN_C uint8_t* EMSCRIPTEN_KEEPALIVE imgExtGetWritePtr(){
    s_buffer_is_A = true;
    return s_bufferA;
}

EXTERN_C const uint8_t* EMSCRIPTEN_KEEPALIVE imgExtGetCurrentBuffer(){
    if(s_buffer_is_A){
        return s_bufferA;
    }
    return s_bufferB;
}

EXTERN_C bool EMSCRIPTEN_KEEPALIVE imgExtReadImageHeader(){
    const uint8_t* ptr = imgExtGetCurrentBuffer();

    // printf("%x %x %x %x \n" , *ptr , *(ptr+1) , *(ptr+2), *(ptr+3) );
    s_current_file = TextureFileFormatSelector::CreateFileFormat(ptr);
    if(!s_current_file){
        return false;
    }
    s_current_file->LoadHeader(ptr);
    return true;
}

EXTERN_C bool EMSCRIPTEN_KEEPALIVE imgExtExtractImageBody(int mipLevel,int fileLength){

    uint8_t *input , *output;
    SwapBuffer(&output,&input);

    if(!s_current_file){
        return false;
    }
    s_current_file->WriteBodyData(mipLevel,input,fileLength,output,s_BufferSize);
    return true;
}

EXTERN_C void EMSCRIPTEN_KEEPALIVE imgExtSetupBlockDecodeRedeuction(int x,int y){
    if(x < 1){x=1;}
    if(y < 1){y=1;}
    s_reductionX = x;
    s_reductionY = y;
}


EXTERN_C int EMSCRIPTEN_KEEPALIVE imgExtGetDestImgWidth(){
    if(s_current_file){
        return (s_current_file->GetWidth() + s_reductionX - 1 )/ s_reductionX;
    }
    return 0;
}

EXTERN_C int EMSCRIPTEN_KEEPALIVE imgExtGetDestImgHeight(){
    if(s_current_file){
        return (s_current_file->GetHeight() + s_reductionY - 1 ) / s_reductionY;
    }
    return 0;
}
EXTERN_C void* EMSCRIPTEN_KEEPALIVE imgExtDecodeImage(){
    if(!s_current_file){
        return nullptr;
    }
    uint8_t *input , *output;
    SwapBuffer(&output,&input);
    memset(output,0, imgExtGetDestImgWidth()*imgExtGetDestImgHeight()*4);
    
    int p1,p2;
    IFileFormat::TextureFormat textureFormat = s_current_file->GetFormat(&p1,&p2);
    switch(textureFormat){
        case IFileFormat::TextureFormat::TextureASTC:
            DataUtility::DecodeAstc( 
                s_current_file->GetWidth(),s_current_file->GetHeight(),
                s_reductionX,s_reductionY,
                p1,p2,output,input);
            break;
        case IFileFormat::TextureFormat::TextureDXT1:
            DataUtility::DecodeDXT1( 
                s_current_file->GetWidth(),s_current_file->GetHeight(),
                s_reductionX,s_reductionY,
                output,input);
            break;
        case IFileFormat::TextureFormat::TextureDXT5:
            DataUtility::DecodeDXT5( 
                s_current_file->GetWidth(),s_current_file->GetHeight(),
                s_reductionX,s_reductionY,
                output,input);
            break;
        case IFileFormat::TextureFormat::TextureBC7:
            DataUtility::DecodeBC7( 
                s_current_file->GetWidth(),s_current_file->GetHeight(),
                s_reductionX,s_reductionY,
                output,input);
            break;
        case IFileFormat::TextureFormat::TextureETC2:
            if(p1 == 0){
                DataUtility::DecodeETC2_RGB( 
                    s_current_file->GetWidth(),s_current_file->GetHeight(),
                    s_reductionX,s_reductionY,
                    output,input);
            }else if(p1 == 1){
                DataUtility::DecodeETC2_RGBA1( 
                    s_current_file->GetWidth(),s_current_file->GetHeight(),
                    s_reductionX,s_reductionY,
                    output,input);
            }else if(p1 == 8){
                DataUtility::DecodeETC2_RGBA8( 
                    s_current_file->GetWidth(),s_current_file->GetHeight(),
                    s_reductionX,s_reductionY,
                    output,input);
            }
            break;
    }

    return output;
}


EXTERN_C void EMSCRIPTEN_KEEPALIVE imgExtYFlipRGBAImage(){
    uint8_t *input , *output;
    SwapBuffer(&output,&input);

    int w = imgExtGetDestImgWidth();
    int h = imgExtGetDestImgHeight();

     DataUtility::YFlipRGBAImage(output,input,w,h);

}


EXTERN_C int EMSCRIPTEN_KEEPALIVE imgExtCreatePngFromRGBAData(){
    uint8_t *input , *output;
    SwapBuffer(&output,&input);

    int w = imgExtGetDestImgWidth();
    int h = imgExtGetDestImgHeight();
    size_t val = CreatePngDataToMemory( output , s_BufferSize,input, w,h);
    return static_cast<int>(val);
}


// BASE64
EXTERN_C int EMSCRIPTEN_KEEPALIVE imgExtBase64Size(int srcSize){
    return Base64Encoder::GetBase64EncodeDestSize(srcSize) + 22 ;
}

EXTERN_C uint8_t* EMSCRIPTEN_KEEPALIVE imgExtBase64Execute(int srcSize){
    const uint8_t *headstr = reinterpret_cast<const uint8_t*>("data:image/png;base64,");
    uint8_t *input , *output;
    SwapBuffer(&output,&input);
    uint8_t *outputHead = output;
    for(int i=0;i<22;++i){
        output[i] = headstr[i];
    }

    Base64Encoder::Base64Encode(output+22,input,srcSize);
    return outputHead;
}
