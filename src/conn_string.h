#pragma once
#include <cctype>
#include <string>
#include <unordered_map>

namespace pydcports {

// 解析 "key=value;key=value" / "key=value\nkey=value" 形式的连接串。
inline std::unordered_map<std::string, std::string> ParseConnString(const std::string& s) {
    std::unordered_map<std::string, std::string> map;
    size_t pos = 0;
    while (pos < s.size()) {
        while (pos < s.size() && (s[pos] == ';' || s[pos] == '\n' || s[pos] == ' ' || s[pos] == '\t')) ++pos;
        size_t eq = s.find('=', pos);
        if (eq == std::string::npos) break;
        std::string key = s.substr(pos, eq - pos);
        while (!key.empty() && (key.back() == ' ' || key.back() == '\t')) key.pop_back();
        size_t semi = s.find_first_of(";\n", eq + 1);
        std::string value = (semi == std::string::npos) ? s.substr(eq + 1) : s.substr(eq + 1, semi - eq - 1);
        size_t b = value.find_first_not_of(" \t\"");
        size_t e = value.find_last_not_of(" \t\"");
        if (b == std::string::npos) {
            value.clear();
        } else {
            value = value.substr(b, e - b + 1);
        }
        if (!key.empty()) {
            // 键名归一化为小写，保证大小写不敏感匹配
            for (char& c : key) {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            map[key] = value;
        }
        pos = (semi == std::string::npos) ? s.size() : semi + 1;
    }
    return map;
}

inline std::string GetValue(const std::unordered_map<std::string, std::string>& map,
                            std::initializer_list<const char*> keys) {
    for (const char* k : keys) {
        auto it = map.find(k);
        if (it != map.end() && !it->second.empty()) {
            return it->second;
        }
    }
    return std::string();
}

}  // namespace pydcports
