#include "Decompress_Huffman.h"
#include "../Decompress_Universal/Decompress_Universal.h"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <random>

using namespace std;

namespace {
struct Node {
    optional<uint8_t> character;
    bool isLeaf;
    Node* left;
    Node* right;

    Node(uint8_t ch) : character(ch), isLeaf(true), left(nullptr), right(nullptr) {}

    Node(Node* l, Node* r) : character(nullopt), isLeaf(false), left(l), right(r) {}

    ~Node() {
        delete left;
        delete right;
    }
};

Node* rebuildTree(const vector<uint8_t>& treeBytes, size_t& pos) {
    if (pos >= treeBytes.size()) return nullptr;
    uint8_t indicator = treeBytes[pos++];

    if ((indicator & 0x01) == 0) {
        if (pos >= treeBytes.size()) return nullptr;
        return new Node(treeBytes[pos++]);
    }

    Node* right = rebuildTree(treeBytes, pos);
    Node* left = right ? rebuildTree(treeBytes, pos) : nullptr;
    if (!right || !left) {
        delete right;
        delete left;
        return nullptr;
    }
    return new Node(left, right);
}

void unscrambleTree(Node* node, mt19937 rng) {
    if (node->isLeaf) {
        return;
    }

    if (rng() % 2 == 0) {
        swap(node->left, node->right);
    }

    unscrambleTree(node->right, rng);
    unscrambleTree(node->left, rng);
}

string fail(const string& message) {
    cerr << "Error: " << message << endl;
    return "";
}
}

string DecompressHuffman(ifstream& file, string& password, const string& outputBase) {
    unsigned char mask = 0x00;
    int passwordHash = hash<string>{}(password);
    mt19937 rng(passwordHash);
    file.ignore(1);

    if (!password.empty()) {
        mask = static_cast<unsigned char>(passwordHash & 0xFF);
    }

    uint8_t fileExtensionLength = 0;
    file.read(reinterpret_cast<char*>(&fileExtensionLength), 1);

    vector<uint8_t> fileExtensionVector = readBytes(file, fileExtensionLength, mask);
    if (fileExtensionVector.size() != fileExtensionLength) return fail("File header is truncated.");
    string fileExtension(fileExtensionVector.begin(), fileExtensionVector.end());

    uint16_t treeLength = 0;
    uint32_t encodedBytesLength = 0;
    uint32_t originalSize = 0;
    file.read(reinterpret_cast<char*>(&treeLength), 2);
    file.read(reinterpret_cast<char*>(&encodedBytesLength), 4);
    file.read(reinterpret_cast<char*>(&originalSize), 4);
    if (!file) return fail("File header is truncated.");

    vector<uint8_t> treeBuffer = readBytes(file, treeLength, mask);
    vector<uint8_t> encodedBytes = readBytes(file, encodedBytesLength, mask);
    file.close();

    if (treeBuffer.size() != treeLength || encodedBytes.size() != encodedBytesLength) {
        return fail("File is truncated or corrupt.");
    }
    if (!isSafeExtension(fileExtension)) {
        return fail("Corrupt header (wrong password?).");
    }

    string decodedData;

    if (originalSize > 0) {
        size_t treePos = 0;
        unique_ptr<Node> root(rebuildTree(treeBuffer, treePos));
        if (!root) return fail("Corrupt Huffman tree (wrong password?).");

        if (!password.empty()) {
            unscrambleTree(root.get(), rng);
        }

        if (root->isLeaf) {
            decodedData.assign(originalSize, static_cast<char>(root->character.value()));
        } else {
            if (static_cast<uint64_t>(encodedBytes.size()) * 8 < originalSize) {
                return fail("Bitstream is shorter than the original size (wrong password?).");
            }

            decodedData.reserve(originalSize);
            Node* currentNode = root.get();

            for (size_t i = 0; i < encodedBytes.size() && decodedData.size() < originalSize; ++i) {
                uint8_t byte = encodedBytes[i];

                for (int j = 0; j < 8 && decodedData.size() < originalSize; ++j) {
                    bool bit = (byte >> (7 - j)) & 1;
                    currentNode = bit ? currentNode->right : currentNode->left;

                    if (currentNode->isLeaf) {
                        decodedData.push_back(static_cast<char>(currentNode->character.value()));
                        currentNode = root.get();
                    }
                }
            }
        }

        if (decodedData.size() != originalSize) {
            return fail("Corrupt bitstream: decoded size does not match the original size.");
        }
    }

    string outputName = outputBase + fileExtension;
    ofstream out(outputName, ios::binary);
    if (!out) return fail("Could not create output file " + outputName);
    out.write(decodedData.data(), decodedData.size());
    out.close();

    return outputName;
}
