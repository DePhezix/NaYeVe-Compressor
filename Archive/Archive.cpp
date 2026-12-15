#include "Archive.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace std;
namespace fs = std::filesystem;

namespace {
const char MAGIC[4] = {'N', 'C', 'A', 'R'};
const uint8_t VERSION = 1;
const uint8_t ENTRY_FILE = 0;
const uint8_t ENTRY_DIRECTORY = 1;

void putInt(string& out, uint64_t value, int bytes) {
    for (int i = 0; i < bytes; ++i) {
        out.push_back(static_cast<char>((value >> (8 * i)) & 0xFF));
    }
}

struct Reader {
    const string& data;
    size_t pos = 0;

    explicit Reader(const string& d) : data(d) {}

    bool has(uint64_t n) const { return data.size() - pos >= n; }

    bool readInt(uint64_t& value, int bytes) {
        if (!has(bytes)) return false;
        value = 0;
        for (int i = 0; i < bytes; ++i) {
            value |= static_cast<uint64_t>(static_cast<unsigned char>(data[pos + i])) << (8 * i);
        }
        pos += bytes;
        return true;
    }
};

bool isSafeRelativePath(const fs::path& path) {
    if (path.empty() || path.is_absolute() || path.has_root_name() || path.has_root_directory()) {
        return false;
    }
    for (const auto& part : path) {
        if (part == "..") return false;
    }
    return true;
}

string toUtf8(const fs::path& path) {
    auto u8 = path.generic_u8string();
    return string(u8.begin(), u8.end());
}

fs::path fromUtf8(const string& text) {
    return fs::path(u8string(text.begin(), text.end()));
}
}

string packFolder(const fs::path& folder) {
    vector<fs::path> entries;
    for (const auto& entry : fs::recursive_directory_iterator(folder)) {
        if (entry.is_symlink()) continue;
        if (entry.is_directory() || entry.is_regular_file()) {
            entries.push_back(entry.path());
        }
    }
    sort(entries.begin(), entries.end());

    string blob(MAGIC, sizeof(MAGIC));
    blob.push_back(static_cast<char>(VERSION));
    putInt(blob, entries.size(), 4);

    for (const auto& path : entries) {
        string relative = toUtf8(fs::relative(path, folder));
        if (relative.size() > 0xFFFF) {
            throw runtime_error("Path is too long: " + relative);
        }

        bool isDirectory = fs::is_directory(path);
        blob.push_back(static_cast<char>(isDirectory ? ENTRY_DIRECTORY : ENTRY_FILE));
        putInt(blob, relative.size(), 2);
        blob += relative;

        if (!isDirectory) {
            ifstream in(path, ios::binary);
            if (!in) throw runtime_error("Could not read file: " + relative);

            string content((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
            putInt(blob, content.size(), 8);
            blob += content;
        }
    }

    return blob;
}

bool looksLikeArchive(const string& data) {
    return data.size() >= sizeof(MAGIC) + 1 + 4 && data.compare(0, sizeof(MAGIC), MAGIC, sizeof(MAGIC)) == 0;
}

long long unpackFolder(const string& data, const fs::path& destination) {
    if (!looksLikeArchive(data)) {
        cerr << "Error: Not a folder archive." << endl;
        return -1;
    }

    Reader reader(data);
    reader.pos = sizeof(MAGIC);

    uint64_t version = 0, entryCount = 0;
    reader.readInt(version, 1);
    reader.readInt(entryCount, 4);
    if (version != VERSION) {
        cerr << "Error: Unsupported archive version." << endl;
        return -1;
    }

    error_code ec;
    fs::create_directories(destination, ec);
    if (ec) {
        cerr << "Error: Could not create " << destination.string() << ": " << ec.message() << endl;
        return -1;
    }

    long long filesExtracted = 0;
    for (uint64_t i = 0; i < entryCount; ++i) {
        uint64_t type = 0, pathLength = 0;
        if (!reader.readInt(type, 1) || !reader.readInt(pathLength, 2) || !reader.has(pathLength)) {
            cerr << "Error: Archive is truncated." << endl;
            return -1;
        }

        string relativeText = data.substr(reader.pos, pathLength);
        reader.pos += pathLength;

        fs::path relative = fromUtf8(relativeText);
        if (!isSafeRelativePath(relative)) {
            cerr << "Error: Archive contains an unsafe path: " << relativeText << endl;
            return -1;
        }
        fs::path target = destination / relative;

        if (type == ENTRY_DIRECTORY) {
            fs::create_directories(target, ec);
        } else if (type == ENTRY_FILE) {
            uint64_t size = 0;
            if (!reader.readInt(size, 8) || !reader.has(size)) {
                cerr << "Error: Archive is truncated." << endl;
                return -1;
            }

            fs::create_directories(target.parent_path(), ec);
            ofstream out(target, ios::binary);
            if (!out) {
                cerr << "Error: Could not create " << target.string() << endl;
                return -1;
            }
            out.write(data.data() + reader.pos, static_cast<streamsize>(size));
            reader.pos += size;
            ++filesExtracted;
        } else {
            cerr << "Error: Unknown entry type in archive." << endl;
            return -1;
        }
    }

    return filesExtracted;
}
