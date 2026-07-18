
// 初期化時の処理
Module.onRuntimeInitialized = function() {
    _imgExtInitializeBuffer();
    // const data = new Uint8Array([10, 20, 31, 42]);
    // Module.HEAPU8.set( data,ptr);
    ExecuteDecode();
};

async function ExecuteDecode(){
    let imgExts = document.getElementsByClassName("img-extention");
    let imgExtLength = imgExts.length;
    for(let i = 0; i < imgExtLength; ++i ){
        let imgExt = imgExts[i];
        if(imgExt.tagName.toUpperCase() != "IMG"){
            return;
        }
        // window.alert(imgExt.dataset.src);
        const srcPath = imgExt.dataset.src;
        const response = await fetch(srcPath);
        if (!response.ok) {
            console.warn("response error " + imgExt.dataset.src);
            continue;
        }
        const bin = await response.arrayBuffer(); // ArrayBufferとして取得
        DecodeImage(bin,imgExt);
    }

}

function DecodeImage(bin,imgExt){
    const uint8Array = new Uint8Array(bin);
    // Copy to buffer
    const writePtr = _imgExtGetWritePtr();
    Module.HEAPU8.set( uint8Array,writePtr )
    // read header
    if( !_imgExtReadImageHeader()){
        console.warn(imgExt.dataset.src + " can not read ImageHeader");
        return;
    }
    // extract body
    _imgExtExtractImageBody(0,bin.length);

    // Decode Image
    const rx = Number.parseInt(imgExt.dataset.reductionx, 10);
    const reductionX = Number.isNaN(rx) ? 1 : rx;
    const ry = Number.parseInt(imgExt.dataset.reductiony, 10);
    const reductionY = Number.isNaN(rx) ? 1 : rx;

    _imgExtSetupBlockDecodeRedeuction(reductionX,reductionY);
    _imgExtDecodeImage();

    // yflip
    if(imgExt.dataset.yflip){
        _imgExtYFlipRGBAImage();
    }

    // generate PNG
    const pngSize = _imgExtCreatePngFromRGBAData();
    let base64Size = _imgExtBase64Size(pngSize);

    const resultPtr = _imgExtBase64Execute(pngSize);
    let resultArray = new Uint8Array(Module.HEAPU8.buffer, resultPtr, base64Size);

    const text = new TextDecoder().decode(resultArray);
    let srcData = text;

    imgExt.setAttribute("src",srcData);
}

/**
async function DownloadPng(){
    const response = await fetch("img/test.png");

    if (!response.ok) {
        throw new Error(`レスポンスステータス: ${response.status}`);
    }
    const bin = await response.arrayBuffer(); // ArrayBufferとして取得
    const writePtr = _imgExtGetWritePtr();
    const uint8Array = new Uint8Array(bin);
    Module.HEAPU8.set( uint8Array,writePtr );

    let base64Size = _imgExtBase64Size(bin.byteLength);
    //window.alert(base64Size);
    const resultPtr = _imgExtBase64Execute(bin.byteLength);

    let tag = document.getElementById("externalImg");    
    let imgTag = document.createElement("img");

    let resultArray = new Uint8Array(Module.HEAPU8.buffer, resultPtr, base64Size);
    const text = new TextDecoder().decode(resultArray);
    let srcData = "data:image/png;base64," + text;

    imgTag.setAttribute("src",srcData);
    tag.appendChild(imgTag);
} */
