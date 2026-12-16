#pragma once

#include <string>
#include <string_view>

namespace eagler::text {

// A desktop install ships shared fonts beside the executable. The selected
// content directory can independently override the fonts or the character map.
template<class Exists>
std::string DesktopFontAsset(const std::string& data, std::string_view name,
                             const char* base, Exists exists) {
    const auto local = data + "/" + std::string(name);
    if (!base || !*base || exists(local)) return local;
    // ReadCp932Table tries the combined map first. Let it reach a local
    // standalone map before considering the installed combined one.
    if (name == "fonts/codepages.bin" && exists(data + "/fonts/cp932.bin")) return local;
    const auto installed = std::string(base) + std::string(name);
    return exists(installed) ? installed : local;
}

} // namespace eagler::text
