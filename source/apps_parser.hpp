#pragma once
#include <string>
#include <vector>

struct AppEntry {
    std::string name;
    std::string url;
    std::string dest;
};

inline std::string extractJsonString(const std::string& block, const std::string& key) {
    std::string pat = "\"" + key + "\"";
    size_t kPos = block.find(pat);
    if (kPos == std::string::npos) return "";
    size_t colon = block.find(':', kPos + pat.size());
    if (colon == std::string::npos) return "";
    size_t q1 = block.find('"', colon + 1);
    if (q1 == std::string::npos) return "";
    size_t q2 = block.find('"', q1 + 1);
    if (q2 == std::string::npos) return "";
    return block.substr(q1 + 1, q2 - q1 - 1);
}

inline std::vector<AppEntry> parseAppsJson(const std::string& jsonText) {
    std::vector<AppEntry> result;
    size_t pos = 0;
    while ((pos = jsonText.find('{', pos)) != std::string::npos) {
        size_t end = jsonText.find('}', pos);
        if (end == std::string::npos) break;
        std::string obj = jsonText.substr(pos, end - pos + 1);
        AppEntry item;
        item.name = extractJsonString(obj, "name");
        item.url  = extractJsonString(obj, "url");
        item.dest = extractJsonString(obj, "dest");
        if (!item.name.empty() && !item.url.empty()) {
            result.push_back(item);
        }
        pos = end + 1;
    }
    return result;
}
