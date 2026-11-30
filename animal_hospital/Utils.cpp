#include "Utils.h"
#include <fstream>
#include <sstream>

std::string DirOf(const std::string& path) {
    size_t k = path.find_last_of("/\\");
    return k == std::string::npos ? std::string() : path.substr(0, k + 1);
}

std::string BaseOf(const std::string& path) {
    size_t k = path.find_last_of("/\\");
    return k == std::string::npos ? path : path.substr(k + 1);
}

bool FileExists(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return f.good();
}

std::string Trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

std::string ReadTextFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return "";
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::string FindAsset(const std::string& relPath) {
    const char* prefixes[] = { "", "../", "../../", "../../../", "animal_hospital/" };
    for (const char* p : prefixes) {
        std::string c = std::string(p) + relPath;
        if (FileExists(c)) return c;
    }
    return "";
}
