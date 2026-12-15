#pragma once
#include <cerrno>
#include <cstdio>
#ifdef _WIN32
#include <filesystem>
#endif

namespace eagler::audio {
// Only absence is optional. Empty, damaged and inaccessible files still go
// through the decoder's error path instead of silently hiding bad resources.
inline bool music_file_missing(const char* path) {
#ifdef _WIN32
    const auto native = std::filesystem::u8path(path);
    auto* file = _wfopen(native.c_str(), L"rb");
#else
    auto* file = std::fopen(path, "rb");
#endif
    if (file) {
        std::fclose(file);
        return false;
    }
    return errno == ENOENT;
}
}
