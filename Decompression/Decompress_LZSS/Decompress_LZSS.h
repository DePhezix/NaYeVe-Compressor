#ifndef DataStructuresProject_COMPUTER_PROGRAMMING_DECOMPRESS_LZSS_H
#define DataStructuresProject_COMPUTER_PROGRAMMING_DECOMPRESS_LZSS_H

#include <fstream>
#include <string>

std::string Decompress_LZSS(std::ifstream& file, const std::string& outputBase = "decompressed");

#endif
