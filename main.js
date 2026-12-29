function textureMessage(english, japanese) {
    return globalThis.document?.documentElement.lang === "ja" ? japanese : english;
}

function DecodeImage(bin, imgExt, options = imgExt?.dataset ?? {}) {
    const size = bin.byteLength;
    if (size > _imgExtGetBufferSize()) throw new Error(textureMessage("The file exceeds 64 MiB.", "ファイルが64 MiBを超えています。"));
    const ptr = _imgExtGetWritePtr();
    if (!ptr) throw new Error(textureMessage("Could not allocate memory.", "メモリを確保できませんでした。"));
    Module.HEAPU8.set(new Uint8Array(bin), ptr);
    if (!_imgExtReadImageHeader(size)) {
        throw new Error(textureMessage("The file format is unsupported or the file is invalid.", "未対応の形式か、ファイルの内容が不正です。"));
    }
    const mip = Number(options.mip ?? 0);
    const levels = _imgExtGetMipLevelNum();
    if (!Number.isInteger(mip) || mip < 0 || mip >= levels || !_imgExtExtractImageBody(mip, size)) {
        throw new Error(textureMessage("Could not load the selected mip level.", "指定されたミップレベルを読み込めません。"));
    }
    const reductionX = Number.parseInt(options.reductionx, 10) || 1;
    const reductionY = Number.parseInt(options.reductiony, 10) || 1;
    _imgExtSetupBlockDecodeRedeuction(reductionX, reductionY);
    const width = _imgExtGetDestImgWidth();
    const height = _imgExtGetDestImgHeight();
    if (width * height * 4 > _imgExtGetBufferSize()) {
        throw new Error(textureMessage("The image is too large. Select a lower-resolution mip level.", "画像が大きすぎます。小さいミップレベルを選んでください。"));
    }
    if (!_imgExtDecodeImage()) throw new Error(textureMessage("Could not decode the texture.", "テクスチャを展開できませんでした。"));
    if (options.yflip === true || options.yflip === "true" || options.yflip === "1") {
        _imgExtYFlipRGBAImage();
    }
    const pixels = new Uint8ClampedArray(Module.HEAPU8.buffer, _imgExtGetCurrentBuffer(), width * height * 4);
    const canvas = document.createElement("canvas");
    canvas.width = width;
    canvas.height = height;
    canvas.getContext("2d").putImageData(new ImageData(pixels, width, height), 0, 0);
    if (imgExt) imgExt.src = canvas.toDataURL("image/png");
    return { canvas, levels, format: UTF8ToString(_imgExtGetFormatName()) };
}

async function ExecuteDecode() {
    for (const img of document.querySelectorAll("img.img-extention[data-src]")) {
        try {
            const response = await fetch(img.dataset.src);
            if (!response.ok) throw new Error("HTTP " + response.status);
            DecodeImage(await response.arrayBuffer(), img);
        } catch (error) {
            console.warn(img.dataset.src, error);
        }
    }
}

Module.onRuntimeInitialized = function() {
    _imgExtInitializeBuffer();
    if (typeof document === "undefined") return;
    const start = () => {
        if (document.getElementById("texture-viewer")) startViewer();
        ExecuteDecode();
    };
    if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", start);
    else start();
};
