#!/bin/bash

mkdir -p build
mkdir -p build/obj

emcc -c main.cpp -o build/obj/main.o
emcc -c 3rdParty/astc_decomp/astc_decomp.cpp -o build/obj/astc_decomp.o

emcc -o build/index.html --shell-file template.html -s EXPORTED_RUNTIME_METHODS="['HEAPU8']" -s INITIAL_HEAP=134217728 build/obj/main.o build/obj/astc_decomp.o


