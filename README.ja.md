# RawTextureViewerForBrowser

ブラウザで2Dテクスチャを開き、ミップレベルごとにプレビューしてPNGに保存できます。ファイルはブラウザ内で処理します。

[デモページを開く](https://wotakuro.github.io/RawTextureViewerForBrowser/index.ja.html)

## 起動

ビルド済みの `build/` をプロジェクトのルートから配信します。

```sh
python3 -m http.server 8000 --bind 127.0.0.1 --directory build
```

[http://127.0.0.1:8000/index.ja.html](http://127.0.0.1:8000/index.ja.html) を開き、「ファイルを開く」から選択するか、画面にファイルをドロップします。WebAssemblyの読み込みにはHTTPサーバーを使います。

ミップの0は最高解像度です。KTXの `KTXorientation` を反映し、必要に応じて「上下反転」で表示方向を切り替えられます。「PNGで保存」は表示中のミップと向きを使います。

## 対応形式

| ファイル | データ形式 |
| --- | --- |
| ASTC | 2D LDR、4×4から12×12までの14種類のブロック |
| DDS | BC1 (DXT1)、BC2 (DXT3)、BC3 (DXT5)、BC7、RGBA8、BGRA8。DX10拡張対応 |
| KTX 1 | ASTC LDR、ETC1、ETC2 RGB / RGB+A1 / RGBA8、BC1 / BC2 / BC3 / BC7、RGBA8、BGRA8 |
| KTX 2 | ASTC LDR、ETC2 RGB / RGB+A1 / RGBA8、BC1 / BC2 / BC3 / BC7、RGBA8、BGRA8。追加圧縮なしのデータ |

対象は単一の2D画像です。キューブマップ、配列、3D、HDR、Basis Universal、Zstandardなどの追加圧縮は未対応です。入力は64 MiBまで、展開後のRGBAは1ミップあたり64 MiB（約1,678万画素）までです。大きな画像では小さいミップを選択してください。

## 再ビルド

Emscripten SDKを有効にしたシェルで `./build.sh -j4` を実行します。`build/img_ext.js` と `build/img_ext.wasm` が生成されます。

## 既存ページへの埋め込み

`img_ext.js` と `img_ext.wasm` を同じディレクトリに配置します。`data-src` で取得元を指定し、任意でミップ番号、上下反転、各軸の縮小率を指定できます。

```html
<script defer src="img_ext.js"></script>
<img class="img-extention" data-src="texture.dds" data-mip="0" data-yflip="true"
     data-reductionx="2" data-reductiony="2" alt="テクスチャ">
```

WebAssemblyの関数を直接使う場合は、`imgExtReadImageHeader` に入力データのバイト数を渡してください。

## 参照仕様

- [DDS_HEADER](https://learn.microsoft.com/en-us/windows/win32/direct3ddds/dds-header) / [DDS_HEADER_DXT10](https://learn.microsoft.com/en-us/windows/win32/direct3ddds/dds-header-dxt10)
- [KTX 1](https://registry.khronos.org/KTX/specs/1.0/ktxspec.v1.html) / [KTX 2](https://github.khronos.org/KTX-Specification/ktxspec.v2.html)
