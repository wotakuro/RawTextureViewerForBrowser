#pragma once
#include "IFileFormat.h"

class FileFormatDds : public IFileFormat {
public:
    bool LoadHeader(const uint8_t* data, int size) override;
};
