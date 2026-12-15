#ifndef DataStructuresProject_COMPUTER_PROGRAMMING_ARCHIVE_H
#define DataStructuresProject_COMPUTER_PROGRAMMING_ARCHIVE_H

#include <filesystem>
#include <string>

inline const char* const ARCHIVE_EXTENSION = ".ncar";

std::string packFolder(const std::filesystem::path& folder);

bool looksLikeArchive(const std::string& data);

long long unpackFolder(const std::string& data, const std::filesystem::path& destination);

#endif
