#include <cctype>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>

#include "Archive/Archive.h"
#include "Compression/Naive_Huffman/Naive_Huffman.h"
#include "Compression/Naive_LZSS/Naive_LZSS.h"
#include "Compression/Huffman/Huffman.h"
#include "Compression/LZSS/LZSS.h"

#include "Decompression/Decompress_Huffman/Decompress_Huffman.h"
#include "Decompression/Decompress_LZSS/Decompress_LZSS.h"
using namespace std;

static string cleanPath(string path) {
    while (!path.empty() && isspace(static_cast<unsigned char>(path.back()))) path.pop_back();
    size_t start = 0;
    while (start < path.size() && isspace(static_cast<unsigned char>(path[start]))) ++start;
    path.erase(0, start);

    if (path.size() >= 2 && ((path.front() == '"' && path.back() == '"') ||
                             (path.front() == '\'' && path.back() == '\''))) {
        path = path.substr(1, path.size() - 2);
    }
    return path;
}

static const char* const FOLDER_OUTPUT = "decompressed_folder";
static const char* const SINGLE_EXTENSION = ".na";
static const char* const DOUBLE_EXTENSION = ".ye";
static const char* const FOLDER_EXTENSION = ".ve";

static bool hasCompressedExtension(const string& path) {
    const string extension = filesystem::path(path).extension().string();
    return extension == SINGLE_EXTENSION || extension == DOUBLE_EXTENSION || extension == FOLDER_EXTENSION;
}

int main() {
    char initialChoice;
    cout << "Compression? (y/n) " << endl;
    cin >> initialChoice;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    if (initialChoice == 'y' || initialChoice == 'Y') {
        int compressionType;
        bool correctNumberInput = false;

        char encryptionChoice;
        string password = "";

        string filePath = "";
        string fileExtension = "";
        string fileData = "";
        bool isFolder = false;

        do {
            cout << "Choose your compression type: " << endl;
            // cout << "1. Naive Huffman" << endl;
            cout << "1. Huffman" << endl;
            // cout << "3. Naive LZSS" << endl;
            cout << "2. LZSS" << endl;
            // cout << "5. Huffman + LZSS" << endl;
            cout << "3. LZSS + Huffman" << endl;
            cin >> compressionType;
            if (!cin) {
                cin.clear();
                compressionType = 0;
            }
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            if (compressionType <= 3 && compressionType >= 1) {
                correctNumberInput = true;
            } else {
                cout << "Wrong Number Input. Try Again" << endl;
            }
        } while (!correctNumberInput);

        while (true) {
            cout << "File or folder path: ";
            getline(cin, filePath);
            filesystem::path inputPath(cleanPath(filePath));

            error_code ec;
            if (filesystem::is_directory(inputPath, ec)) {
                try {
                    fileData = packFolder(inputPath);
                    fileExtension = ARCHIVE_EXTENSION;
                    isFolder = true;
                    break;
                } catch (const exception& e) {
                    cout << "Folder could not be read: " << e.what() << ". Try Again" << endl;
                    continue;
                }
            }

            ifstream originalFile(inputPath, ios::in | ios::binary);

            if (originalFile.is_open()) {
                fileData.assign(
                    (istreambuf_iterator<char>(originalFile)),
                    istreambuf_iterator<char>()
                );
                fileExtension = inputPath.extension().string();
                originalFile.close();
                break;
            }
            cout << "File or folder could not be located. Try Again" << endl;
        }

        if (fileData.size() > numeric_limits<uint32_t>::max()) {
            cerr << "Input is too large (the format supports up to 4 GB)." << endl;
            return 1;
        }

        cout << "Obfuscate the compressed file? (n): ";
        cin >> encryptionChoice;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (encryptionChoice == 'y' || encryptionChoice == 'Y') {
            cout << "Password for later decryption: ";
            getline(cin, password);
            if (password.empty()) {
                cout << "Empty password, the file will not be obfuscated." << endl;
            }
        }
        const size_t originalSize = fileData.size();
        const string outputFile = string("compressed") +
            (isFolder ? FOLDER_EXTENSION : compressionType >= 5 ? DOUBLE_EXTENSION : SINGLE_EXTENSION);
        ofstream out(outputFile, ios::binary);


        switch (compressionType) {
            // case 1:
            //     Naive_Huffman(out, fileData, password, fileExtension); break;
            case 1:
                Huffman(out, fileData, password, fileExtension); break;
            // case 3:
            //     Naive_LZSS(fileExtension, out, fileData); break;
            case 2:
                LZSS(fileExtension, out, fileData); break;
            // case 5: {
            //     ofstream tempOut("temp.bin", ios::binary);
            //     Huffman(tempOut, fileData, password, fileExtension);
            //     tempOut.close();

            //     ifstream compressedFile("temp.bin", ios::binary);
            //     fileData.assign(istreambuf_iterator<char>(compressedFile), istreambuf_iterator<char>());
            //     fileExtension = filesystem::path("temp.bin").extension().string();

            //     compressedFile.close();
            //     remove("temp.bin");

            //     LZSS(fileExtension, out, fileData);
            //     out.seekp(0, ios::beg);
            //     unsigned char newVersion = password.empty() ? 0x04 : 0x05;
            //     out.write(reinterpret_cast<char*>(&newVersion), 1);
            //     break;
            // }
            case 3: {
                ofstream tempOut("temp.bin", ios::binary);
                LZSS(fileExtension, tempOut, fileData);
                tempOut.close();

                ifstream compressedFile("temp.bin", ios::binary);
                fileData.assign(istreambuf_iterator<char>(compressedFile), istreambuf_iterator<char>());
                fileExtension = filesystem::path("temp.bin").extension().string();

                compressedFile.close();
                remove("temp.bin");

                Huffman(out, fileData, password, fileExtension);
                out.seekp(0, ios::beg);
                unsigned char newVersion = password.empty() ? 0x06 : 0x07;
                out.write(reinterpret_cast<char*>(&newVersion), 1);
                break;
            }
            default:
                cout << "Error Occured" << endl;
        }

        out.close();

        error_code ec;
        auto compressedSize = filesystem::file_size(outputFile, ec);
        if (!ec) {
            cout << "Compression successful: " << originalSize << " bytes -> " << compressedSize
                 << " bytes (" << outputFile << ")." << endl;
        }
    } else {
        string filePath = "";
        string password = "";
        uint8_t fileType = 0;

        do {
            cout << "File Path: ";

            getline(cin, filePath);
            filePath = cleanPath(filePath);

            if (!hasCompressedExtension(filePath)) {
                cout << "Only .na, .ye and .ve files can be decompressed. Try Again" << endl;
                continue;
            }

            ifstream originalFile(filePath, ios::in | ios::binary);
            if (originalFile.is_open()) {
                originalFile.read(reinterpret_cast<char*>(&fileType), 1);

                originalFile.close();
                break;
            }
            cout << "File could not be opened. Try Again" << endl;
        } while (true);
        if (fileType == 0x02 || fileType == 0x05 || fileType == 0x07) {
            cout << "The file has been detected to be obfuscated. Please enter password: ";
            getline(cin, password);
        }

        string outputName;
        const string stageBase = "decompress_stage";

        switch (fileType) {
            case 0x01:
            case 0x02: {
                ifstream originalFile(filePath, ios::binary);
                outputName = DecompressHuffman(originalFile, password); break;
            }
            case 0x03: {
                ifstream originalFile(filePath, ios::binary);
                outputName = Decompress_LZSS(originalFile); break;
            }
            case 0x04:
            case 0x05:
                {
                ifstream originalFile(filePath, ios::binary);
                string stageFile = Decompress_LZSS(originalFile, stageBase);

                ifstream secondFile(stageFile, ios::binary);
                outputName = DecompressHuffman(secondFile, password);
                secondFile.close();
                remove(stageFile.c_str());
                break;
            }
            case 0x06:
            case 0x07: {
                ifstream originalFile(filePath, ios::binary);
                string stageFile = DecompressHuffman(originalFile, password, stageBase);
                if (stageFile.empty()) break;

                ifstream secondFile(stageFile, ios::binary);
                outputName = Decompress_LZSS(secondFile);
                secondFile.close();
                remove(stageFile.c_str());
                break;
            }
            default:
                cerr << "Invalid File Type!" << endl;
        }

        if (!outputName.empty()) {
            bool isFolderArchive = filesystem::path(outputName).extension() == ARCHIVE_EXTENSION;

            if (isFolderArchive) {
                ifstream archiveFile(outputName, ios::binary);
                string archiveData((istreambuf_iterator<char>(archiveFile)), istreambuf_iterator<char>());
                archiveFile.close();

                if (looksLikeArchive(archiveData)) {
                    long long fileCount = unpackFolder(archiveData, FOLDER_OUTPUT);
                    if (fileCount >= 0) {
                        remove(outputName.c_str());
                        cout << "Decompression successful. Extracted " << fileCount << " file(s) into "
                             << FOLDER_OUTPUT << "/" << endl;
                    }
                    else {
                        cerr << "The folder could not be restored; the raw archive was kept as "
                             << outputName << endl;
                    }
                    return 0;
                }
            }

            error_code ec;
            auto size = filesystem::file_size(outputName, ec);
            cout << "Decompression successful. (" << (ec ? 0 : size) << " bytes) -> " << outputName << endl;
        }
    }

    return 0;
}
