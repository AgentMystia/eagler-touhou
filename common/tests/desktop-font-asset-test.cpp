#include <eagler/text/DesktopFontAsset.hpp>

#include <cassert>
#include <set>

int main() {
    std::set<std::string> files;
    const auto resolve = [&](const char* name) {
        return eagler::text::DesktopFontAsset("data", name, "bin/",
            [&](const std::string& path) { return files.count(path) != 0; });
    };
    for (const auto* name : {"fonts/codepages.bin", "fonts/msgothic.ttc", "unifont.otf"}) {
        const auto local = std::string("data/") + name;
        const auto installed = std::string("bin/") + name;
        assert(resolve(name) == local);
        files.insert(installed);
        assert(resolve(name) == installed);
        files.insert(local);
        assert(resolve(name) == local);
    }
    files.erase("data/fonts/codepages.bin");
    files.insert("data/fonts/cp932.bin");
    assert(resolve("fonts/codepages.bin") == "data/fonts/codepages.bin");
    assert(resolve("fonts/cp932.bin") == "data/fonts/cp932.bin");
}
