#include "TextureFileFormatSelector.h"
#include "FileFormatAstc.h"
#include "FileFormatDds.h"
#include "FileFormatKtx.h"

IFileFormat* TextureFileFormatSelector::CreateFileFormat(const uint8_t* data, int size) {
    if (!data || size < 4) return nullptr;
    // 同時に開くファイルは1つ。再読み込み時に前のヘッダーを残さない。
    static FileFormatAstc astc;
    static FileFormatDds dds;
    static FileFormatKtx ktx;
    IFileFormat* file = nullptr;
    if (std::memcmp(data, "\x13\xab\xa1\x5c", 4) == 0) {
        astc = {};
        file = &astc;
    } else if (std::memcmp(data, "DDS ", 4) == 0) {
        dds = {};
        file = &dds;
    } else if (std::memcmp(data, "\xabKTX", 4) == 0) {
        ktx = {};
        file = &ktx;
    }
    return file && file->LoadHeader(data, size) ? file : nullptr;
}
