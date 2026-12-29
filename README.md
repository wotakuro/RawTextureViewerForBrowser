# RawTextureViewerForBrowser

[日本語版 README](README.ja.md)

Open 2D textures in your browser, preview individual mip levels, and save them as PNG files. The viewer processes files locally in your browser.

[Try the live demo](https://wotakuro.github.io/RawTextureViewerForBrowser/)

## Run locally

The viewer loads WebAssembly over HTTP. From the project root, serve the prebuilt files in `build/` with this command:

```sh
python3 -m http.server 8000 --bind 127.0.0.1 --directory build
```

Open [http://127.0.0.1:8000/](http://127.0.0.1:8000/). Click **ファイルを開く** (Open file) to select a texture, or drag and drop it onto the page.

Mip level 0 has the highest resolution. The viewer honors the `KTXorientation` metadata in KTX files. Toggle **上下反転** (Flip vertically) to change the orientation. Click **PNGで保存** (Save as PNG) to export the displayed mip level in its current orientation.

## Supported formats

| File format | Texture formats |
| --- | --- |
| ASTC | 2D LDR, all 14 block sizes from 4×4 to 12×12 |
| DDS | BC1 (DXT1), BC2 (DXT3), BC3 (DXT5), BC7, RGBA8, BGRA8. Supports the DX10 header extension. |
| KTX 1 | ASTC LDR, ETC1, ETC2 RGB / RGB+A1 / RGBA8, BC1 / BC2 / BC3 / BC7, RGBA8, BGRA8 |
| KTX 2 | ASTC LDR, ETC2 RGB / RGB+A1 / RGBA8, BC1 / BC2 / BC3 / BC7, RGBA8, BGRA8. Requires data without supercompression. |

The viewer supports single 2D images. It does not support cubemaps, texture arrays, 3D textures, HDR, Basis Universal, or supercompression schemes such as Zstandard.

Input files can be up to 64 MiB. Each mip level can contain up to 64 MiB of decoded RGBA data (about 16.8 million pixels). For large images, select a lower-resolution mip level.

## Rebuild

Run `./build.sh -j4` in a shell with the Emscripten SDK activated. This generates `build/img_ext.js` and `build/img_ext.wasm`.

## Embed textures in an existing page

Place `img_ext.js` and `img_ext.wasm` in the same directory. Set `data-src` to the texture URL. You can also specify the mip level, whether to flip the image vertically, and the downsampling factor for each axis.

```html
<script defer src="img_ext.js"></script>
<img class="img-extention" data-src="texture.dds" data-mip="0" data-yflip="true"
     data-reductionx="2" data-reductiony="2" alt="Texture">
```

If you call the WebAssembly functions directly, pass the input size in bytes to `imgExtReadImageHeader`.

## Reference specifications

- [DDS_HEADER](https://learn.microsoft.com/en-us/windows/win32/direct3ddds/dds-header) / [DDS_HEADER_DXT10](https://learn.microsoft.com/en-us/windows/win32/direct3ddds/dds-header-dxt10)
- [KTX 1](https://registry.khronos.org/KTX/specs/1.0/ktxspec.v1.html) / [KTX 2](https://github.khronos.org/KTX-Specification/ktxspec.v2.html)
