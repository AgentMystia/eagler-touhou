#include <eagler/io/SdlReadFile.hpp>
#include <eagler/io/SdlWriteFile.hpp>
#include <chrono>
#include <filesystem>

int main() {
    namespace fs = std::filesystem;
    using eagler::io::ReplaceSdlFile;
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto root = fs::temp_directory_path() / ("eagler-save-" + std::to_string(stamp));
    if (!fs::create_directory(root)) return 1;
    const auto utf8 = (root / "test save.dat").u8string();
    const std::string path(utf8.begin(), utf8.end());
    const auto temp = path + ".tmp";
    const std::vector<std::uint8_t> original{1, 0, 2, 3};
    std::vector<std::uint8_t> data;
    if (!ReplaceSdlFile(path, original.data(), original.size()) || fs::exists(fs::u8path(temp))) return 2;
    // A failed staging write must not truncate a previously valid save.
    if (!fs::create_directory(fs::u8path(temp)) || ReplaceSdlFile(path, original.data(), 1)) return 3;
    if (!eagler::io::ReadSdlFile(path.c_str(), data, 4) || data != original) return 4;
    if (!fs::remove(fs::u8path(temp)) || !ReplaceSdlFile(path, original.data(), 2)) return 5;
    if (!eagler::io::ReadSdlFile(path.c_str(), data, 4) || data.size() != 2 || data[0] != 1 || data[1] != 0) return 6;
    if (!fs::remove(fs::u8path(path)) || !fs::remove(root)) return 7;
    return 0;
}
