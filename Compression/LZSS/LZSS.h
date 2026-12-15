#ifndef DataStructuresProject_COMPUTER_PROGRAMMING_LZSS_H
#define DataStructuresProject_COMPUTER_PROGRAMMING_LZSS_H

#include <fstream>
#include <string>
using namespace std;

void LZSS (string& fileExtension, ofstream& out, string& fileData, int searchBufferSize = 8192, int lookAheadBufferSize = 32);


#endif
