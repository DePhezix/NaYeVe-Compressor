cmake_minimum_required(VERSION 4.0)
project(DataStructuresProject)

set(CMAKE_CXX_STANDARD 20)

add_executable(DataStructuresProject main.cpp
        Archive/Archive.cpp
        Archive/Archive.h
        Compression/Naive_Huffman/Naive_Huffman.cpp
        Compression/Naive_Huffman/Naive_Huffman.h
        Compression/Huffman_Universal/Huffman_Universal.h
        Compression/Huffman_Universal/Huffman_Universal.cpp
        Compression/Huffman/Huffman.cpp
        Compression/Huffman/Huffman.h
        Compression/Naive_LZSS/Naive_LZSS.cpp
        Compression/Naive_LZSS/Naive_LZSS.h
        Decompression/Decompress_Huffman/Decompress_Huffman.cpp
        Decompression/Decompress_LZSS/Decompress_LZSS.h
        Decompression/Decompress_LZSS/Decompress.LZSS.cpp
        Decompression/Decompress_Universal/Decompress_Universal.h
        Decompression/Decompress_Universal/Decompress_Universal.cpp
        Compression/LZSS/LZSS.cpp
        Compression/LZSS/LZSS.h)
