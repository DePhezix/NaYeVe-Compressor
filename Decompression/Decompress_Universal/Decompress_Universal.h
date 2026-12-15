#ifndef DataStructuresProject_COMPUTER_PROGRAMMING_DECOMPRESS_UNIVERSAL_H
#define DataStructuresProject_COMPUTER_PROGRAMMING_DECOMPRESS_UNIVERSAL_H

#include <vector>
#include <cstdint>
#include <fstream>
#include <string>
using namespace std;

vector<uint8_t> readBytes(ifstream& inFile, size_t numBytes, unsigned char mask = 0x00);

bool isSafeExtension(const string& extension);

#endif
