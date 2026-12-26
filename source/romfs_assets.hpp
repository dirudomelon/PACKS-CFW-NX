#pragma once
#include <cstdio>
#include <string>

struct RomfsAssetStatus {
    bool hasSplash = false;
    bool hasGuiIcon = false;
    bool hasAppsJson = false;
};

inline bool fileExistsAndNonEmpty(const char* path) {
    FILE* f = std::fopen(path, "rb");
    if (!f) return false;
    std::fseek(f, 0, SEEK_END);
    long sz = std::ftell(f);
    std::fclose(f);
    return sz > 0;
}

inline RomfsAssetStatus checkRomfsAssets() {
    RomfsAssetStatus st;
    st.hasSplash = fileExistsAndNonEmpty("romfs:/assets/splash.png");
    st.hasGuiIcon = fileExistsAndNonEmpty("romfs:/assets/gui_icon.PNG") || fileExistsAndNonEmpty("romfs:/assets/gui_icon.png");
    st.hasAppsJson = fileExistsAndNonEmpty("romfs:/apps.json");
    return st;
}
