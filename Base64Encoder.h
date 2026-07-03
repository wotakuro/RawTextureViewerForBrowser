#ifndef BASE64ENCODER_H
#define BASE64ENCODER_H

#include <stdio.h>
///////////////// Base 64 /////////////////////
class Base64Encoder{
    static constexpr uint8_t sBase64EncodingTable[64] {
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
    static void Base64Encode(uint8_t* dest,const uint8_t* source,int srcSize);
};

#endif