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

#include "Base64Encoder.h"
#include "DataUtility.h"
#include "textureFileFormats/TextureFileFormatSelector.h"


static uint8_t *s_heapBuffer = nullptr;
static uint8_t *s_bufferA = nullptr;
static uint8_t *s_bufferB = nullptr;
static uint8_t s_buffer_is_A = 1;
static IFileFormat *s_current_file = nullptr;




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
    s_current_file = TextureFileFormatSelector::CreateFileFormat(ptr);
    if(!s_current_file){
        return false;
    }
    s_current_file->LoadHeader(ptr);
    return true;
}

EXTERN_C void* EMSCRIPTEN_KEEPALIVE imgExtDecodeImage(){
    uint8_t *input , *output;
    SwapBuffer(&output,&input);
    // todo;
    return output;
}




EXTERN_C int EMSCRIPTEN_KEEPALIVE imgExtGetCurrentImgWidth(){
    if(s_current_file){
        return s_current_file->GetWidth();
    }
    return 0;
}

EXTERN_C int EMSCRIPTEN_KEEPALIVE imgExtGetCurrentImgHeight(){
    if(s_current_file){
        return s_current_file->GetHeight();
    }
    return 0;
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
