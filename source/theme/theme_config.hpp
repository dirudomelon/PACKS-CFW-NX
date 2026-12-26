#pragma once
#include <string>
#include <cstdint>

enum class AppTheme { Red, Black, Purple };
struct ThemeColors { uint32_t bgRgba; uint32_t accentRgba; uint32_t panelRgba; };

inline std::string themeToString(AppTheme t) {
if (t == AppTheme::Black) return "black";
if (t == AppTheme::Purple) return "purple";
return "red";
}

inline ThemeColors getThemeColors(AppTheme theme) {
switch (theme) {
    case AppTheme::Black:  return {0x0D0D0FFF, 0x3A3A40FF, 0x18181CFF};
    case AppTheme::Purple: return {0x140A24FF, 0x8A2BE2FF, 0x241242FF};
    case AppTheme::Red:
    default:               return {0x160808FF, 0xD91E2AFF, 0x290E10FF};
}
}
