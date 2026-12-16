#pragma once

#include <filesystem>
#include <system_error>

namespace eagler::io {

#ifdef _WIN32
bool EquivalentFiles(const std::filesystem::path& first, const std::filesystem::path& second,
                     std::error_code& error) noexcept;

bool EquivalentFiles(const std::filesystem::path& first, const std::filesystem::path& second);
#else
inline bool EquivalentFiles(const std::filesystem::path& first, const std::filesystem::path& second,
                            std::error_code& error) noexcept {
    return std::filesystem::equivalent(first, second, error);
}

inline bool EquivalentFiles(const std::filesystem::path& first, const std::filesystem::path& second) {
    return std::filesystem::equivalent(first, second);
}
#endif

} // namespace eagler::io
