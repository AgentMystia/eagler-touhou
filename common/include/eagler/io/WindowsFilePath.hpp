#pragma once

#ifdef _WIN32
#include <windows.h>
#include <filesystem>
#include <string>

namespace eagler::io {

// Keep ordinary Win32 paths unchanged. Directory creation can hit the
// legacy limit at 248 characters, before a file reaches MAX_PATH.
inline std::filesystem::path WindowsFilePath(std::filesystem::path path) {
    path.make_preferred();
    const auto& name = path.native();
    if (name.size() < 248 || name.compare(0, 4, L"\\\\?\\") == 0 ||
        name.compare(0, 4, L"\\\\.\\") == 0) return path;
    // Resolve dot segments before opting into extended path syntax. Use
    // Win32 here because MinGW lexical normalization can lose the UNC root.
    const auto size = GetFullPathNameW(name.c_str(), 0, nullptr, nullptr);
    if (!size) return path;
    std::wstring normal(size, L'\0');
    const auto written = GetFullPathNameW(name.c_str(), size, normal.data(), nullptr);
    if (!written || written >= size) return path;
    normal.resize(written);
    if (normal.compare(0, 2, L"\\\\") == 0)
        return L"\\\\?\\UNC\\" + normal.substr(2);
    return L"\\\\?\\" + normal;
}

} // namespace eagler::io
#endif
