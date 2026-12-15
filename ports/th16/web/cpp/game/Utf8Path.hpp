#pragma once

#include <cstdio>
#ifdef _WIN32
#include <filesystem>
#endif

namespace th16 {

// SDL、命令行与存档目录统一使用 UTF-8。Windows 的窄字符文件 API 使用系统代码页，
// 在交给文件流或 CRT 前转成原生路径。浏览器和 WASI 直接使用 UTF-8。
template<class Path>
auto native_path(const Path& path) {
#ifdef _WIN32
    return std::filesystem::u8path(path);
#else
    return path;
#endif
}

inline std::FILE* open_binary_input(const char* path) {
#ifdef _WIN32
    return _wfopen(native_path(path).c_str(), L"rb");
#else
    return std::fopen(path, "rb");
#endif
}

} // namespace th16
