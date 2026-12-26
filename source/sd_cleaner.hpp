#pragma once
#include <cstdio>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>

inline bool removePathRecursive(const std::string& path) {
    struct stat st{};
    if (lstat(path.c_str(), &st) != 0) return true;

    if (S_ISDIR(st.st_mode)) {
        DIR* dir = opendir(path.c_str());
        if (!dir) return false;
        struct dirent* ent;
        while ((ent = readdir(dir)) != nullptr) {
            if (std::strcmp(ent->d_name, ".") == 0 || std::strcmp(ent->d_name, "..") == 0) continue;
            std::string child = path;
            if (child.back() != '/') child.push_back('/');
            child += ent->d_name;
            removePathRecursive(child);
        }
        closedir(dir);
        return (rmdir(path.c_str()) == 0);
    }
    return (std::remove(path.c_str()) == 0);
}

inline void cleanLegacyCfwFilesOnSd() {
    const char* targets[] = {
        "sdmc:/atmosphere",
        "sdmc:/bootloader",
        "sdmc:/config",
        "sdmc:/scripts",
        "sdmc:/boot.dat",
        "sdmc:/boot.ini",
        "sdmc:/exosphere.ini",
        "sdmc:/hbmenu.nro",
        "sdmc:/payload.bin"
    };
    for (const char* t : targets) {
        removePathRecursive(t);
    }
}
