#pragma once
#include "theme_config.hpp"
#include <cstdio>
#include <sys/stat.h>

inline AppTheme loadThemeFromSd() {
FILE* f = std::fopen("sdmc:/config/aio-dirudomelon-mod/theme.json", "rb");
if (!f) return AppTheme::Red;
char buf[128] = {0};
std::fread(buf, 1, sizeof(buf) - 1, f);
std::fclose(f);
std::string raw(buf);
if (raw.find("black") != std::string::npos) return AppTheme::Black;
if (raw.find("purple") != std::string::npos) return AppTheme::Purple;
return AppTheme::Red;
}

inline bool saveThemeToSd(AppTheme theme) {
mkdir("sdmc:/config", 0777);
mkdir("sdmc:/config/aio-dirudomelon-mod", 0777);
FILE* f = std::fopen("sdmc:/config/aio-dirudomelon-mod/theme.json", "wb");
if (!f) return false;
std::string json = "{\"theme\":\"" + themeToString(theme) + "\"}\n";
std::fwrite(json.data(), 1, json.size(), f);
std::fclose(f);
return true;
}
