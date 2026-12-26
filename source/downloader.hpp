#pragma once
#include <cstdio>
#include <string>
#include <sys/stat.h>
#include <curl/curl.h>

inline size_t writeFileCallback(void* ptr, size_t size, size_t nmemb, void* userdata) {
    FILE* fp = static_cast<FILE*>(userdata);
    return std::fwrite(ptr, size, nmemb, fp);
}

inline bool downloadToFile(const std::string& url, const std::string& outPath) {
    mkdir("sdmc:/config", 0777);
    mkdir("sdmc:/config/aio-dirudomelon-mod", 0777);
    mkdir("sdmc:/config/aio-dirudomelon-mod/downloads", 0777);

    FILE* fp = std::fopen(outPath.c_str(), "wb");
    if (!fp) return false;

    CURL* curl = curl_easy_init();
    if (!curl) {
        std::fclose(fp);
        return false;
    }

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeFileCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);

    CURLcode res = curl_easy_perform(curl);
    long code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);

    curl_easy_cleanup(curl);
    std::fclose(fp);

    return (res == CURLE_OK && code >= 200 && code < 400);
}
