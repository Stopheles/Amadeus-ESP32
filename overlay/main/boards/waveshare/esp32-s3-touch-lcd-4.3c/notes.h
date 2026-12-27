#pragma once
#include <cstdio>
#include <string>
#include <mutex>
#include <sys/stat.h>
#include <cerrno>

namespace amadeus {
// The caller supplies a private directory. Only numeric slots can become paths.
inline std::string note(const std::string& root, int slot, const std::string& action,
                        const std::string& text = {}) {
    static std::mutex gate;
    std::lock_guard<std::mutex> lock(gate);
    if (slot < 1 || slot > 32) return "invalid slot";
    const auto path = root + "/N" + std::to_string(slot) + ".TXT";
    struct stat st{};
    const bool found = stat(path.c_str(), &st) == 0;
    if (!found && errno != ENOENT) return "storage error";
    if (action == "save") {
        if (found) return "occupied; choose an empty slot";
        if (text.empty() || text.size() > 512 || text.find('\0') != std::string::npos)
            return "invalid size";
        FILE* file = fopen(path.c_str(), "wb");
        if (!file) return "write failed";
        const auto n = fwrite(text.data(), 1, text.size(), file);
        const int rc = fclose(file);
        if (n != text.size() || rc) {
            remove(path.c_str());
            return "write failed";
        }
        return "saved";
    }
    if (!found) return "empty";
    if (action == "forget") return remove(path.c_str()) == 0 ? "deleted" : "delete failed";
    if (action != "read" || st.st_size <= 0 || st.st_size > 512) return "invalid note";
    std::string value(st.st_size, '\0');
    FILE* file = fopen(path.c_str(), "rb");
    if (!file) return "read failed";
    const auto n = fread(value.data(), 1, value.size(), file);
    fclose(file);
    return n == value.size() ? "note: " + value : "read failed";
}
}
