#include <eagler/audio/MusicFile.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>

int main() {
    namespace fs = std::filesystem;
    using eagler::audio::music_file_missing;
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = fs::temp_directory_path() / fs::u8path(u8"\u97f3\u4e50 \U0001F3B5 " + std::to_string(stamp));
    if (!fs::create_directory(dir)) return 1;
    const auto track = dir / "track.ogg";
    const auto name = track.u8string();
    const bool missing = music_file_missing(name.c_str());
    // Only absence allows silent fallback. An empty or invalid track must
    // reach the decoder even when its directory uses non-ASCII characters.
    std::ofstream(track, std::ios::binary).close();
    const bool empty = music_file_missing(name.c_str());
    std::ofstream(track, std::ios::binary) << "broken";
    const bool corrupt = music_file_missing(name.c_str());
    fs::remove(track);
    fs::remove(dir);
    return missing && !empty && !corrupt ? 0 : 1;
}
