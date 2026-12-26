#pragma once
#include <cstdio>
#include <string>

inline std::string readJsonFile(const char* path) {
FILE* f = std::fopen(path, "rb");
if (!f) return "";
std::fseek(f, 0, SEEK_END);
long sz = std::ftell(f);
std::rewind(f);
if (sz <= 0 || sz > 1048576) { std::fclose(f); return ""; }
std::string data(static_cast<size_t>(sz), '\0');
size_t readBytes = std::fread(&data[0], 1, static_cast<size_t>(sz), f);
std::fclose(f);
data.resize(readBytes);
return data;
}
