#include <cstdio>
#include <string>
#include <vector>
#include <switch.h>
#include "theme/theme_config.hpp"
#include "theme/theme_storage.hpp"
#include "apps_loader.hpp"
#include "apps_parser.hpp"
#include "downloader.hpp"
#include "zip_extractor.hpp"
#include "romfs_assets.hpp"
#include "sd_cleaner.hpp"

inline bool endsWith(const std::string& s, const std::string& suf) {
    return s.size() >= suf.size() && s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
}

inline std::vector<AppEntry> loadCatalog(bool romfsOk, const char* sdPath, const char* romPath) {
    std::string raw = readJsonFile(sdPath);
    if (raw.empty() && romfsOk) raw = readJsonFile(romPath);
    return parseAppsJson(raw);
}

inline const char* ansiAccent(AppTheme t) {
    if (t == AppTheme::Purple) return "\x1b[35m";
    if (t == AppTheme::Black)  return "\x1b[37m";
    return "\x1b[31m";
}

int main(int argc, char **argv) {
    consoleInit(NULL);
    Result rc = romfsInit();
    socketInitializeDefault();
    curl_global_init(CURL_GLOBAL_DEFAULT);

    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);

    AppTheme currentTheme = loadThemeFromSd();
    RomfsAssetStatus assets = R_SUCCEEDED(rc) ? checkRomfsAssets() : RomfsAssetStatus{};

    std::vector<AppEntry> cfwList   = loadCatalog(R_SUCCEEDED(rc), "sdmc:/config/aio-dirudomelon-mod/cfw.json",   "romfs:/cfw.json");
    std::vector<AppEntry> appsList  = loadCatalog(R_SUCCEEDED(rc), "sdmc:/config/aio-dirudomelon-mod/apps.json",  "romfs:/apps.json");
    std::vector<AppEntry> portsList = loadCatalog(R_SUCCEEDED(rc), "sdmc:/config/aio-dirudomelon-mod/ports.json", "romfs:/ports.json");

    int tab = 0; // 0 = CFW, 1 = APPS, 2 = PORTS
    size_t selected = 0;
    std::string status = "Listo";

    auto tabName = [&](int t) -> const char* {
        if (t == 0) return "CFW";
        if (t == 1) return "APPS";
        return "PORTS";
    };

    auto currentList = [&]() -> std::vector<AppEntry>& {
        if (tab == 0) return cfwList;
        if (tab == 1) return appsList;
        return portsList;
    };

    auto installSelected = [&](bool cleanBefore) {
        auto& list = currentList();
        if (list.empty()) return;
        if (selected >= list.size()) selected = 0;
        const AppEntry& item = list[selected];

        if (cleanBefore) {
            status = "Limpiando SD previa a instalacion...";
            // draw se llamara justo despues o en cada paso
            printf("\x1b[33m%s\n\x1b[0m", status.c_str());
            consoleUpdate(NULL);
            cleanLegacyCfwFilesOnSd();
        }

        bool isZip = endsWith(item.url, ".zip") || (!item.dest.empty() && item.dest.back() == '/');
        std::string dlPath = isZip
            ? "sdmc:/config/aio-dirudomelon-mod/downloads/pkg.zip"
            : (item.dest.empty() ? "sdmc:/config/aio-dirudomelon-mod/downloads/pkg.nro" : item.dest);

        if (!isZip && !item.dest.empty()) {
            ensureDirsForPath(item.dest);
        }

        status = "Descargando " + item.name + "...";
        consoleClear();
        printf("%s=== AIO-DIRUDOMELON MOD (dirudomelon) ===\x1b[0m\n%s\n", ansiAccent(currentTheme), status.c_str());
        consoleUpdate(NULL);

        bool ok = downloadToFile(item.url, dlPath);

        if (ok && isZip) {
            status = "Extrayendo " + item.name + "...";
            consoleClear();
            printf("%s=== AIO-DIRUDOMELON MOD (dirudomelon) ===\x1b[0m\n%s\n", ansiAccent(currentTheme), status.c_str());
            consoleUpdate(NULL);
            ok = extractZipToDir(dlPath, item.dest.empty() ? "sdmc:/switch/" : item.dest);
            std::remove(dlPath.c_str());
        }

        status = ok ? ("Instalado: " + item.name) : ("Error en: " + item.name);
    };

    auto draw = [&]() {
        const auto& list = currentList();
        const char* col = ansiAccent(currentTheme);
        consoleClear();
        printf("%s===========================================\n", col);
        printf("=== AIO-DIRUDOMELON MOD (dirudomelon) ===\n");
        printf("===========================================\x1b[0m\n");
        printf("Seccion: %s[%s]\x1b[0m | Tema: %s[%s]\x1b[0m | Splash:%s Icono:%s\n",
               col, tabName(tab), col, themeToString(currentTheme).c_str(),
               assets.hasSplash ? "OK" : "NO",
               assets.hasGuiIcon ? "OK" : "NO");
        printf("Estado: %s\n\n", status.c_str());

        for (size_t i = 0; i < list.size(); ++i) {
            if (i == selected) {
                printf("%s> [%zu] %s -> %s\x1b[0m\n", col, i + 1, list[i].name.c_str(), list[i].dest.c_str());
            } else {
                printf("  [%zu] %s -> %s\n", i + 1, list[i].name.c_str(), list[i].dest.c_str());
            }
        }
        printf("\n[L/R] Seccion | [Arriba/Abajo] Mover | [A] Instalar | [Y] Limpiar+Instalar | [X] Tema | [+] Salir\n");
        consoleUpdate(NULL);
    };

    draw();
    while (appletMainLoop()) {
        padUpdate(&pad);
        u64 kDown = padGetButtonsDown(&pad);
        bool changed = false;
        auto& list = currentList();

        if (kDown & HidNpadButton_R) {
            tab = (tab + 1) % 3;
            selected = 0;
            changed = true;
        }
        if (kDown & HidNpadButton_L) {
            tab = (tab + 2) % 3;
            selected = 0;
            changed = true;
        }
        if ((kDown & HidNpadButton_Down) && !list.empty()) {
            selected = (selected + 1) % list.size();
            changed = true;
        }
        if ((kDown & HidNpadButton_Up) && !list.empty()) {
            selected = (selected == 0) ? (list.size() - 1) : (selected - 1);
            changed = true;
        }
        if ((kDown & HidNpadButton_A) && !list.empty()) {
            installSelected(false);
            changed = true;
        }
        if ((kDown & HidNpadButton_Y) && !list.empty()) {
            installSelected(true);
            changed = true;
        }
        if (kDown & HidNpadButton_X) {
            if (currentTheme == AppTheme::Red) currentTheme = AppTheme::Black;
            else if (currentTheme == AppTheme::Black) currentTheme = AppTheme::Purple;
            else currentTheme = AppTheme::Red;
            saveThemeToSd(currentTheme);
            changed = true;
        }
        if (changed) draw();
        if (kDown & HidNpadButton_Plus) break;
    }

    curl_global_cleanup();
    socketExit();
    if (R_SUCCEEDED(rc)) romfsExit();
    consoleExit(NULL);
    return 0;
}
