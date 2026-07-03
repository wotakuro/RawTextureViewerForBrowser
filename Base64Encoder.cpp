#include "Base64Encoder.h"

///////////////// Base 64 /////////////////////
void Base64Encoder::Base64Encode(uint8_t* dest,const uint8_t* source,int srcSize){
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
