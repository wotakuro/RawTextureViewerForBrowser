#pragma once
#include "IFileFormat.h"

class FileFormatAstc : public IFileFormat {
public:
    bool LoadHeader(const uint8_t* data, int size) override;
};
