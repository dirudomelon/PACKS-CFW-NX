#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <zlib.h>

inline void ensureDirsForPath(const std::string& fullPath) {
std::string cur;
for (size_t i = 0; i < fullPath.size(); ++i) {
    char c = fullPath[i];
    cur.push_back(c);
    if (c == '/' && cur.size() > 6) {
        if (cur != "sdmc:/") {
            mkdir(cur.c_str(), 0777);
        }
    }
}
}

inline uint16_t readU16LE(const uint8_t* p) {
return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

inline uint32_t readU32LE(const uint8_t* p) {
return static_cast<uint32_t>(p[0]) |
       (static_cast<uint32_t>(p[1]) << 8) |
       (static_cast<uint32_t>(p[2]) << 16) |
       (static_cast<uint32_t>(p[3]) << 24);
}

inline bool inflateEntryToFile(FILE* zipFp, uint32_t compSize, FILE* outFp) {
z_stream strm{};
if (inflateInit2(&strm, -MAX_WBITS) != Z_OK) return false;

uint8_t inBuf[16384];
uint8_t outBuf[16384];
uint32_t remaining = compSize;
int ret = Z_OK;

while (remaining > 0 && ret != Z_STREAM_END) {
    size_t toRead = remaining < sizeof(inBuf) ? remaining : sizeof(inBuf);
    size_t got = std::fread(inBuf, 1, toRead, zipFp);
    if (got == 0) {
        ret = Z_ERRNO;
        break;
    }
    remaining -= static_cast<uint32_t>(got);

    strm.next_in = inBuf;
    strm.avail_in = static_cast<uInt>(got);

    while (strm.avail_in > 0) {
        strm.next_out = outBuf;
        strm.avail_out = sizeof(outBuf);
        ret = inflate(&strm, Z_NO_FLUSH);
        if (ret == Z_STREAM_ERROR || ret == Z_DATA_ERROR || ret == Z_MEM_ERROR) {
            inflateEnd(&strm);
            return false;
        }
        size_t have = sizeof(outBuf) - strm.avail_out;
        if (have > 0 && std::fwrite(outBuf, 1, have, outFp) != have) {
            inflateEnd(&strm);
            return false;
        }
        if (ret == Z_STREAM_END) break;
    }
}

inflateEnd(&strm);
return (ret == Z_STREAM_END);
}

inline bool extractZipToDir(const std::string& zipPath, const std::string& destDir) {
FILE* fp = std::fopen(zipPath.c_str(), "rb");
if (!fp) return false;

std::string baseDest = destDir;
if (!baseDest.empty() && baseDest.back() != '/') baseDest.push_back('/');
ensureDirsForPath(baseDest);

uint8_t hdr[30];
while (std::fread(hdr, 1, sizeof(hdr), fp) == sizeof(hdr)) {
    uint32_t sig = readU32LE(hdr);
    if (sig != 0x04034b50U) break; // Fin de entradas locales ZIP

    uint16_t method = readU16LE(hdr + 8);
    uint32_t compSize = readU32LE(hdr + 18);
    uint16_t nameLen = readU16LE(hdr + 26);
    uint16_t extraLen = readU16LE(hdr + 28);

    std::string entryName(nameLen, '\0');
    if (nameLen > 0 && std::fread(&entryName[0], 1, nameLen, fp) != nameLen) {
        std::fclose(fp);
        return false;
    }
    if (extraLen > 0) {
        std::fseek(fp, extraLen, SEEK_CUR);
    }

    // Evitar traversal fuera del destino
    if (entryName.find("..") != std::string::npos) {
        std::fseek(fp, compSize, SEEK_CUR);
        continue;
    }

    std::string outPath = baseDest + entryName;
    if (!entryName.empty() && entryName.back() == '/') {
        ensureDirsForPath(outPath);
        continue;
    }

    ensureDirsForPath(outPath);
    FILE* outFp = std::fopen(outPath.c_str(), "wb");
    if (!outFp) {
        std::fclose(fp);
        return false;
    }

    bool ok = false;
    if (method == 0) {
        uint8_t buf[16384];
        uint32_t rem = compSize;
        ok = true;
        while (rem > 0) {
            size_t chunk = rem < sizeof(buf) ? rem : sizeof(buf);
            size_t got = std::fread(buf, 1, chunk, fp);
            if (got == 0 || std::fwrite(buf, 1, got, outFp) != got) {
                ok = false;
                break;
            }
            rem -= static_cast<uint32_t>(got);
        }
    } else if (method == 8) {
        ok = inflateEntryToFile(fp, compSize, outFp);
    } else {
        std::fseek(fp, compSize, SEEK_CUR);
        ok = false;
    }

    std::fclose(outFp);
    if (!ok) {
        std::fclose(fp);
        return false;
    }
}

std::fclose(fp);
return true;
}
