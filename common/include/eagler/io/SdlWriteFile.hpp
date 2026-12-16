#pragma once

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>
#include <cstddef>
#include <string>

#ifdef __ANDROID__
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace eagler::io {

// Single writer per path. Android hosts pass absolute app-private save paths.
inline bool ReplaceSdlFile(const std::string& path, const void* bytes, std::size_t size) {
    const auto temporary = path + ".tmp";
    auto* stream = SDL_IOFromFile(temporary.c_str(), "wb");
    if (!stream) return false;
    bool ok = size == 0 || SDL_WriteIO(stream, bytes, size) == size;
#ifdef __ANDROID__
    // Closing alone can leave a zero-length replacement after a sudden shutdown.
    if (ok) ok = SDL_FlushIO(stream);
#endif
    if (!SDL_CloseIO(stream) || !ok) return false;
#ifdef __ANDROID__
    // Persist the name change too. Flushing the file can leave only the .tmp entry.
    const auto parent = path.substr(0, path.find_last_of('/'));
    const int dir = open(parent.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dir < 0) return false;
#endif
    ok = SDL_RenamePath(temporary.c_str(), path.c_str());
#ifdef __ANDROID__
    if (ok) {
        int result;
        do {
            result = fsync(dir);
        } while (result < 0 && errno == EINTR);
        ok = result == 0;
    }
    close(dir);
#endif
    return ok;
}

}
