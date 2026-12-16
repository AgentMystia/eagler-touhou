// MinGW exposes FILE_ID_INFO at the Windows 8 SDK API level.
#if defined(__MINGW32__) && (!defined(_WIN32_WINNT) || _WIN32_WINNT < 0x0602)
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0602
#endif

#include <eagler/io/FileIdentity.hpp>

#ifdef _WIN32
#include <eagler/io/WindowsFilePath.hpp>
#include <windows.h>
#include <cstring>
#include <new>

namespace eagler::io {
namespace {
struct File {
    HANDLE handle;
    explicit File(const std::filesystem::path& path)
        : handle(CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                             nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr)) {}
    ~File() { if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle); }
};

struct Identity {
    FILE_ID_INFO value{};
    bool extended = false;
};

bool ReadIdentity(HANDLE file, Identity& result, std::error_code& error) noexcept {
    if (GetFileInformationByHandleEx(file, FileIdInfo, &result.value, sizeof(result.value))) {
        result.extended = true;
        return true;
    }
    const auto reason = GetLastError();
    if (reason != ERROR_INVALID_PARAMETER && reason != ERROR_INVALID_FUNCTION && reason != ERROR_NOT_SUPPORTED) {
        error.assign(static_cast<int>(reason), std::system_category());
        return false;
    }
    // Older Windows and file systems can provide the 64-bit file ID only.
    BY_HANDLE_FILE_INFORMATION basic{};
    if (!GetFileInformationByHandle(file, &basic)) {
        error.assign(static_cast<int>(GetLastError()), std::system_category());
        return false;
    }
    result.value.VolumeSerialNumber = basic.dwVolumeSerialNumber;
    const ULONGLONG index = (ULONGLONG(basic.nFileIndexHigh) << 32) | basic.nFileIndexLow;
    std::memcpy(result.value.FileId.Identifier, &index, sizeof(index));
    return true;
}
}

bool EquivalentFiles(const std::filesystem::path& first, const std::filesystem::path& second,
                     std::error_code& error) noexcept try {
    error.clear();
    const auto firstPath = WindowsFilePath(first);
    const File a(firstPath);
    if (a.handle == INVALID_HANDLE_VALUE) {
        error.assign(static_cast<int>(GetLastError()), std::system_category());
        return false;
    }
    const auto secondPath = WindowsFilePath(second);
    const File b(secondPath);
    if (b.handle == INVALID_HANDLE_VALUE) {
        error.assign(static_cast<int>(GetLastError()), std::system_category());
        return false;
    }
    Identity x, y;
    if (!ReadIdentity(a.handle, x, error) || !ReadIdentity(b.handle, y, error)) return false;
    return x.extended == y.extended && x.value.VolumeSerialNumber == y.value.VolumeSerialNumber &&
        std::memcmp(x.value.FileId.Identifier, y.value.FileId.Identifier, sizeof(x.value.FileId.Identifier)) == 0;
} catch (const std::bad_alloc&) {
    error = std::make_error_code(std::errc::not_enough_memory);
    return false;
}
// Hosts built without exceptions include the same header for the error_code overload.
bool EquivalentFiles(const std::filesystem::path& first, const std::filesystem::path& second) {
    std::error_code error;
    const bool result = EquivalentFiles(first, second, error);
    if (error) throw std::filesystem::filesystem_error("cannot compare file identity", first, second, error);
    return result;
}
} // namespace eagler::io
#endif
