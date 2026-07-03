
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
        // window.alert(imgExt.dataset.src);
        const response = await fetch(imgExt.dataset.src);
        if (!response.ok) {
            console.warn("response error " + imgExt.dataset.src);
            continue;
        }
        const bin = await response.arrayBuffer(); // ArrayBufferとして取得
        DecodeImage(bin);
    }

}

function DecodeImage(bin){
    const uint8Array = new Uint8Array(bin);
    const writePtr = _imgExtGetWritePtr();
    Module.HEAPU8.set( uint8Array,writePtr )
    console.log("size " + uint8Array.length );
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
