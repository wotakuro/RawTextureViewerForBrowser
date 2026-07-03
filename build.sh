#!/bin/bash

mkdir -p build
mkdir -p build/obj

emcc -c main.cpp -o build/obj/main.o
emcc -c BitmapGenerator.cpp -o build/obj/BitmapGenerator.o
emcc -c Base64Encoder.cpp -o build/obj/Base64Encoder.o
emcc -c DataUtility.cpp -o build/obj/DataUtility.o
emcc -c AIGenerated/BC7Decompressor.cpp -o build/obj/BC7Decompressor.o
emcc -c AIGenerated/DXTDecompressor.cpp -o build/obj/DXTDecompressor.o
emcc -c AIGenerated/ETC2Decompressor.cpp -o build/obj/ETC2Decompressor.o
emcc -c AIGenerated/PngWriter.cpp -o build/obj/PngWriter.o
emcc -c 3rdParty/astc_decomp/astc_decomp.cpp -o build/obj/astc_decomp.o
emcc -c textureFileFormats/TextureFileFormatSelector.cpp -o build/obj/TextureFileFormatSelector.o
emcc -c textureFileFormats/FileFormatAstc.cpp -o build/obj/FileFormatAstc.o

emcc -o build/index.html --shell-file template.html --post-js main.js \
-s EXPORTED_RUNTIME_METHODS="['HEAPU8']" -s INITIAL_HEAP=134217728 \
build/obj/main.o \
build/obj/astc_decomp.o \
build/obj/BC7Decompressor.o \
build/obj/DXTDecompressor.o \
build/obj/ETC2Decompressor.o \
build/obj/PngWriter.o \
build/obj/Base64Encoder.o \
build/obj/TextureFileFormatSelector.o \
build/obj/FileFormatAstc.o \
build/obj/DataUtility.o \


