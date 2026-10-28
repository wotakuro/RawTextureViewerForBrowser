#ifndef IFILE_FORMART_H
#define IFILE_FORMART_H

class IFileFormat{

public:
    // Texture Foramt
    enum TextureFormat{
        TextureASTC,
        TextureDXT1,
        TextureDXT5,
        TextureBC7,
        TextureETC2,
    };

    virtual void LoadHeader(const void *ptr) = 0;
    virtual TextureFormat GetFormat(int *p1,int *p2)const = 0;

    virtual int WriteBodyData(int mipLevel,const void *src,int srcSize,void *dst,int dst_max) const = 0;

    virtual int GetWidth()const = 0;
    virtual int GetHeight()const = 0;
    virtual void Destroy() = 0;
    virtual int GetMipLevelNum()const = 0;
    virtual bool IsLinearColor()const =0;
};
#endif