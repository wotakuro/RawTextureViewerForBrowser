#pragma once
#include "IFileFormat.h"

class FileFormatKtx : public IFileFormat {
public:
    bool LoadHeader(const uint8_t* data, int size) override;
private:
    bool LoadKtx1(const uint8_t* data, int size);
    bool LoadKtx2(const uint8_t* data, int size);
    bool ReadMetadata(const uint8_t* data, uint32_t length, bool swap);
    bool SetGlFormat(uint32_t code);
    bool SetVkFormat(uint32_t code);
};
